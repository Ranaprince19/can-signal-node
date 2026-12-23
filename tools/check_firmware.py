#!/usr/bin/env python3
"""Run the firmware in QEMU and check that it found both injected faults."""
import re
import subprocess
import sys

EXPECTED = {"valid": 38, "crc_errors": 1, "missed": 2, "dropped": 0}

command = ["qemu-system-arm", "-M", "lm3s6965evb", "-nographic",
           "-semihosting-config", "enable=on,target=native", "-kernel", sys.argv[1]]
output = subprocess.run(command, stdin=subprocess.DEVNULL, capture_output=True,
                        text=True, timeout=30).stdout
print(output, end="")

summary = re.search(r"SUMMARY (.*)", output)
if summary is None:
    sys.exit("FAIL: no summary line")
actual = {key: int(value) for key, value in re.findall(r"(\w+)=(-?\d+)", summary.group(1))}
if actual != EXPECTED:
    sys.exit(f"FAIL: expected {EXPECTED}")
print("PASS: firmware found both injected faults")
