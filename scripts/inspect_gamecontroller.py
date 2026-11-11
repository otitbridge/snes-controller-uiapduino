#!/usr/bin/env python3
"""Build a local macOS app and observe IOHID/GameController discovery for 10s."""
import plistlib
from pathlib import Path
import subprocess


def main():
    root = Path(__file__).resolve().parent.parent
    contents = root / ".local/GameControllerProbe.app/Contents"
    executable = contents / "MacOS/inspect_gamecontroller"
    executable.parent.mkdir(parents=True, exist_ok=True)
    (contents / "Info.plist").write_bytes(plistlib.dumps({
        "CFBundleIdentifier": "org.otitbridge.UIAPduinoGameControllerProbe",
        "CFBundleName": "UIAPduino GameController Probe",
        "CFBundleExecutable": executable.name,
        "CFBundlePackageType": "APPL",
        "GCSupportsControllerUserInteraction": True,
        "GCSupportedGameControllers": [
            {"ProfileName": "ExtendedGamepad"}, {"ProfileName": "MicroGamepad"}
        ],
    }))
    subprocess.run([
        "clang", "-fobjc-arc", "-Wall", "-Wextra", "-Werror",
        str(root / "scripts/inspect_gamecontroller.m"),
        "-framework", "AppKit", "-framework", "GameController",
        "-framework", "IOKit", "-o", str(executable),
    ], check=True)
    subprocess.run([str(executable)], check=True, timeout=30)


if __name__ == "__main__":
    main()
