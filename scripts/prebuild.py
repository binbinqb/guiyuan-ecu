"""Verify generated Keil inputs and write the firmware build identity."""

import argparse
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import sys
from xml.etree import ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "project" / "cvm0146_can_diag"
KEIL_PROJECT = PROJECT / "cvm0146_can_diag.uvprojx"
TARGETS = {"baremetal": "CVM0146_BareMetal", "freertos": "CVM0146_FreeRTOS"}


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def write_if_changed(path, contents):
    data = contents.encode("utf-8")
    if not path.exists() or path.read_bytes() != data:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)


def build_dir(backend):
    return ROOT / "build" / "cvm0146_can_diag" / backend


def target_inputs(target):
    options = target.find("TargetOption/TargetArmAds")
    return {
        "includes": options.findtext("Cads/VariousControls/IncludePath"),
        "scatter": options.findtext("LDads/ScatterFile"),
        "groups": [
            {
                "name": group.findtext("GroupName"),
                "include": group.findtext("GroupOption/CommonProperty/IncludeInBuild", "1"),
                "sources": [node.text for node in group.findall("Files/File/FilePath")],
            }
            for group in target.findall("Groups/Group")
        ],
    }


def prebuild(backend):
    output = build_dir(backend)
    manifest = json.loads((output / "configuration.json").read_text(encoding="utf-8"))
    for path, expected in manifest["files"].items():
        if digest(ROOT / path) != expected:
            raise ValueError(f"{path} changed. Run scripts/configure.py again.")

    name = TARGETS[backend]
    target = ET.parse(KEIL_PROJECT).find(f"Targets/Target[TargetName='{name}']")
    if target is None or target_inputs(target) != manifest["target_inputs"]:
        raise ValueError(f"{name} source selection changed. Run scripts/configure.py again.")

    result = subprocess.run(
        ["git", "rev-parse", "--verify", "HEAD"], cwd=ROOT,
        text=True, capture_output=True, check=True,
    )
    commit = result.stdout.strip()
    config_id = manifest["files"][(output / ".config").relative_to(ROOT).as_posix()][:12]
    write_if_changed(
        output / "version.h",
        "#ifndef GUIYUAN_VERSION_H\n#define GUIYUAN_VERSION_H\n\n"
        f'#define GUIYUAN_BUILD_COMMIT "{commit}"\n'
        f'#define GUIYUAN_BUILD_TARGET "{name}"\n'
        f'#define GUIYUAN_BUILD_CONFIG "{config_id}"\n\n'
        "#endif\n",
    )
    print(f"{name}: {commit[:12]} / {config_id}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("backend", choices=TARGETS)
    args = parser.parse_args()
    try:
        prebuild(args.backend)
    except (OSError, ValueError, KeyError, ET.ParseError, subprocess.CalledProcessError) as error:
        sys.exit(f"Prebuild failed for {args.backend}: {error}")
