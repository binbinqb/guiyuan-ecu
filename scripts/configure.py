"""Generate both CVM0146 Keil targets from Kconfig and the CVA SDK."""

import argparse
from copy import deepcopy
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from xml.etree import ElementTree as ET

import kconfiglib

from prebuild import (
    KEIL_PROJECT, PROJECT, ROOT, TARGETS, build_dir, digest, target_inputs,
    write_if_changed,
)

DEVICE_PATH = Path("platform/devices/CVM014x")
FREERTOS_PATH = Path("rtos/freertos")
BOARD = ROOT / "platform/boards/cvm0146_evb"
SOC = ROOT / "platform/cvm0146"


def keil_path(path):
    return os.path.relpath(path, PROJECT).replace("/", "\\")


def defconfig_path(backend):
    return PROJECT / "config" / f"{backend}_defconfig"


def resolve_config(backend):
    path = defconfig_path(backend)
    config = kconfiglib.Kconfig(str(ROOT / "Kconfig"))
    config.load_config(str(path))
    for key, requested in re.findall(r"(?m)^CONFIG_(\w+)=(.+)$", path.read_text(encoding="utf-8")):
        if key not in config.syms or config.syms[key].str_value != requested:
            raise ValueError(f"{path.name}: CONFIG_{key}={requested} could not be applied")
    expected = backend.upper()
    if config.syms[expected].str_value != "y":
        raise ValueError(f"{path.name} must select CONFIG_{expected}")
    return config


def add_group(groups, name, sources, excluded_options=None):
    group = ET.SubElement(groups, "Group")
    ET.SubElement(group, "GroupName").text = name
    if excluded_options is not None:
        group.append(deepcopy(excluded_options))
    files = ET.SubElement(group, "Files")
    for path in sources:
        if not path.is_file():
            raise FileNotFoundError(path)
        file = ET.SubElement(files, "File")
        ET.SubElement(file, "FileName").text = path.name
        ET.SubElement(file, "FileType").text = "2" if path.suffix.lower() == ".s" else "1"
        ET.SubElement(file, "FilePath").text = keil_path(path)


def create_target(template, sdk, backend, config):
    target = deepcopy(template)
    name = TARGETS[backend]
    device = sdk / DEVICE_PATH
    startup = device / "drivers/cpu/startup"
    kernel = sdk / FREERTOS_PATH
    output = build_dir(backend)
    scatter = device / "linker/CVM0146_flash.sct"
    if not scatter.is_file():
        raise FileNotFoundError(scatter)

    target.find("TargetName").text = name
    options = target.find("TargetOption")
    common = options.find("TargetCommonOption")
    common.find("PackID").text = "CVA.M01.1.8.0"
    for field in ("OutputDirectory", "ListingPath"):
        common.find(field).text = keil_path(output) + "\\"
    common.find("OutputName").text = f"guiyuan_{backend}"
    common.find("CreateHexFile").text = "1"
    hook = common.find("BeforeMake")
    hook.find("RunUserProg1").text = "1"
    hook.find("UserProg1Name").text = f'..\\..\\scripts\\prebuild.cmd {backend}'
    hook.find("nStopB1X").text = "2"

    includes = [ROOT, ROOT / "core", BOARD, SOC, output, device, device / "reg"]
    use_freertos = config.syms["FREERTOS"].str_value == "y"
    if use_freertos:
        includes.extend([PROJECT / "config", kernel / "include", kernel / "portable/Keil/ARM_CM4F"])
    arm = options.find("TargetArmAds")
    arm.find("Cads/VariousControls/IncludePath").text = ";".join(map(keil_path, includes))
    arm.find("LDads/ScatterFile").text = keil_path(scatter)

    target.remove(target.find("Groups"))
    groups = ET.SubElement(target, "Groups")
    excluded = ET.Element("GroupOption")
    excluded.append(deepcopy(options.find("CommonProperty")))
    excluded.find("CommonProperty/IncludeInBuild").text = "0"
    group_arm = ET.SubElement(excluded, "GroupArmAds")
    group_arm.extend(deepcopy(arm.find(section)) for section in ("Cads", "Aads"))
    add_group(groups, "Application", [PROJECT / "src/main.c", ROOT / "core/periodic.c",
                                     BOARD / "board.c", SOC / "soc.c"])
    add_group(groups, "CVA Drivers", [
        device / "drivers" / name / f"{name}_drv.c"
        for name in ("clock", "pins", "lpit", "wdg")
    ])
    add_group(groups, "Bare metal", [ROOT / "ports/baremetal/runtime.c", SOC / "wake_tick.c"],
              excluded if use_freertos else None)
    add_group(groups, "CVM0146 Startup", [
        startup / "startup.c", output.parent / "startup_M014x.s",
        startup / "system_M014x.c", SOC / "startup_runtime.c",
    ])
    add_group(groups, "FreeRTOS", [
        ROOT / "ports/freertos/runtime.c",
        kernel / "tasks.c", kernel / "list.c", kernel / "queue.c",
        kernel / "portable/Keil/ARM_CM4F/port.c",
    ], None if use_freertos else excluded)
    return target


def generate(sdk, armclang):
    sdk = sdk.absolute()
    source = sdk / "examples/CVM0146/demo_apps/hello_world/hello_world.uvprojx"
    project = ET.parse(source).getroot()
    targets = project.find("Targets")
    template = targets.find("Target[TargetName='Debug_FLASH']")
    if template is None or template.findtext("uAC6") != "1":
        raise ValueError("Expected the SDK 2-3 Arm Compiler 6 Debug_FLASH target")
    targets.clear()
    startup = sdk / DEVICE_PATH / "drivers/cpu/startup/startup_M014x.S"
    startup_asm = build_dir("baremetal").parent / "startup_M014x.s"
    # MDK 5.24 sends SDK .S files to armasm without C preprocessing.
    result = subprocess.run(
        [armclang, "--target=arm-arm-none-eabi", "-mcpu=cortex-m4", "-E", "-P",
         "-x", "assembler-with-cpp", "-DSTART_FROM_FLASH", str(startup)],
        check=True, capture_output=True,
    )
    write_if_changed(startup_asm, result.stdout.decode("utf-8"))
    for backend in TARGETS:
        config = resolve_config(backend)
        target = create_target(template, sdk, backend, config)
        targets.append(target)

        output = build_dir(backend)
        output.mkdir(parents=True, exist_ok=True)
        resolved = output / ".config"
        header = output / "autoconfig.h"
        config.write_config(str(resolved), save_old=False)
        config.write_autoconf(str(header))
        inputs = [ROOT / "Kconfig", Path(__file__), defconfig_path(backend), resolved,
                  header, startup_asm]
        manifest = {
            "files": {path.relative_to(ROOT).as_posix(): digest(path) for path in inputs},
            "target_inputs": target_inputs(target),
        }
        write_if_changed(output / "configuration.json", json.dumps(manifest, indent=2) + "\n")

    ET.indent(project)
    write_if_changed(KEIL_PROJECT, ET.tostring(project, encoding="unicode", xml_declaration=True) + "\n")
    print(KEIL_PROJECT)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk", type=Path, default=ROOT / "vendor/cva-m01xx",
                        help="path to the unpacked CVA SDK 2-3")
    parser.add_argument("--armclang", default=shutil.which("armclang"),
                        help="path to the Keil armclang executable")
    args = parser.parse_args()
    if not args.armclang:
        parser.error("armclang not found on PATH. Pass --armclang PATH.")
    try:
        generate(args.sdk, args.armclang)
    except subprocess.CalledProcessError as error:
        sys.exit(error.stderr.decode(errors="replace"))
    except (OSError, ValueError, ET.ParseError, kconfiglib.KconfigError) as error:
        sys.exit(f"Configuration failed: {error}")
