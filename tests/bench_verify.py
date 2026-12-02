"""CVM0146 EVB 台架验证：经 UART2 shell 驱动 HAL，并用 Kvaser 核对 CAN0 收发。

用法：
    python tests/bench_verify.py --port COM4 --channel 0

前置：固件已烧录，Kvaser CH1 接板上 CAN0，串口线接板载 USB 转 UART。
"""

import argparse
import sys
import time

import can
import serial


class Shell:
    def __init__(self, port, baud=115200):
        self.ser = serial.Serial(port, baud, timeout=0.2)
        self.ser.reset_input_buffer()

    def run(self, cmd, wait=0.6):
        self.ser.write(cmd.encode() + b"\r")
        self.ser.flush()
        time.sleep(wait)
        data = b""
        deadline = time.time() + wait
        while time.time() < deadline:
            data += self.ser.read(8192)
        return data.decode("utf-8", "replace")

    def close(self):
        self.ser.close()


def check(results, name, ok, detail=""):
    results.append((name, ok, detail))
    print(("  PASS  " if ok else "  FAIL  ") + name + (("  " + detail) if detail else ""))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="COM4", help="shell 串口")
    parser.add_argument("--channel", type=int, default=0, help="Kvaser 通道号")
    parser.add_argument("--bitrate", type=int, default=500000)
    args = parser.parse_args()

    results = []
    sh = Shell(args.port)

    print("[1] 时基与时钟")
    out = sh.run("sys", 0.8)
    check(results, "时基推进", "uptime    = 0 ms" not in out, out.split("+RET")[0].strip().replace("\n", " | "))
    out = sh.run("clock", 0.8)
    check(results, "核心时钟 120 MHz", "clk_core     : 120000000 Hz" in out)
    check(results, "APB 60 MHz", "clk_apb      : 60000000 Hz" in out)

    print("[2] GPIO")
    out = sh.run("gpio list", 1.0)
    for pin in ("LED_R", "LED_G", "LED_B", "BTN1", "BTN2", "BTN3", "CAN0_STB"):
        check(results, "引脚注册 " + pin, pin in out)
    sh.run("gpio LED_R 0", 0.4)
    ok = "LED_R = 0" in sh.run("gpio LED_R", 0.4)
    check(results, "LED_R 输出低电平（点亮）", ok)
    sh.run("gpio LED_R 1", 0.4)
    ok = "LED_R = 1" in sh.run("gpio LED_R", 0.4)
    check(results, "LED_R 恢复高电平（熄灭）", ok)

    print("[3] CAN0 状态")
    out = sh.run("can list", 0.9)
    check(results, "CAN0 已启动 500 kbit/s", "run=1" in out and "baud=500000" in out)

    print("[4] CAN0 发送 → Kvaser 接收")
    bus = can.Bus(interface="kvaser", channel=args.channel, bitrate=args.bitrate)
    while bus.recv(0.05):
        pass
    sh.run("can send 0 123 4 11 22 33 44", 0.7)
    msg = bus.recv(1.5)
    ok = msg is not None and msg.arbitration_id == 0x123 and list(msg.data) == [0x11, 0x22, 0x33, 0x44]
    check(results, "Kvaser 收到 0x123", ok, "" if msg is None else str(list(msg.data)))

    print("[5] Kvaser 发送 → CAN0 接收")
    before = sh.run("can list", 0.9)
    bus.send(can.Message(arbitration_id=0x321, data=[0xAA] * 8, is_extended_id=False))
    time.sleep(0.4)
    after = sh.run("can list", 0.9)
    check(results, "CAN0 收帧计数增加", before != after, after.split("\n")[1].strip())

    print("[6] 按键（需人工配合）")
    print("  请在 3 秒内按住 S2（PTA12），脚本随后读取 BTN1。")
    baseline = sh.run("gpio BTN1", 0.4)
    time.sleep(3.0)
    pressed = sh.run("gpio BTN1", 0.4)
    ok = "BTN1 = 0" in pressed
    check(results, "BTN1 按下读到 0", ok, "未按则为松开态 " + baseline.split("\n")[1].strip())

    bus.shutdown()
    sh.close()

    failed = [r for r in results if not r[1]]
    print("\n总计 %d 项，通过 %d 项，失败 %d 项" % (len(results), len(results) - len(failed), len(failed)))
    for name, _, detail in failed:
        print("  失败：" + name + "  " + detail)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
