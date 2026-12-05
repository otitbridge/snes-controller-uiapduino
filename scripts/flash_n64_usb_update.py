#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Write the initial V1.4 bundle or update only its 14 KiB gamepad partition."""
import argparse
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("install", "update"))
    parser.add_argument("--controller", choices=("n64", "sfc"), default="n64")
    args = parser.parse_args()
    mode, controller = args.mode, args.controller
    root = Path(__file__).resolve().parents[1]
    image = root / f".local/build/{controller}-usb-update" / f"{controller}-{mode}.bin"
    tool = root / ".local/arduino-data/packages/UIAP_HID/tools/uiapflash/1.0.0/uiapflash"
    expected, limit = ("32V003", 16384) if mode == "install" else ("UIAP Gamepad Update", 14336)
    if not image.is_file() or not 0 < image.stat().st_size <= limit:
        raise SystemExit(f"Build {image.name} with scripts/build_n64_usb_update.sh first")
    if not tool.is_file():
        raise SystemExit("Install uiapflash with scripts/setup_arduino.sh first")
    devices = subprocess.run([tool, "--list"], capture_output=True, text=True)
    lines = devices.stdout.splitlines()
    if devices.returncode or len(lines) != 1 or not lines[0].startswith("1209:B803  path="):
        raise SystemExit(f"Connect exactly one board in {expected} mode")
    # The factory loader and the application updater share the flashing protocol
    # and IDs. Only the factory loader may replace the resident updater.
    info = subprocess.check_output(
        ["/usr/sbin/ioreg", "-p", "IOUSB", "-r", "-n", expected, "-d", "1", "-l", "-w0"],
        text=True,
    )
    properties = {line.strip() for line in info.splitlines()}
    if not {f'"USB Product Name" = "{expected}"', '"idVendor" = 4617', '"idProduct" = 47107'} <= properties:
        raise SystemExit(f"Expected {expected} for {mode}; check the startup gesture")
    subprocess.run([tool, "--verbose", "--flash-size", str(limit), image], check=True)


if __name__ == "__main__":
    main()
