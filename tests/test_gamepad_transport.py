#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Execute candidate callbacks and the actual upstream C request routing on host."""
import os
from pathlib import Path
import subprocess
from test_core_keyboard import extract_function


def main(profile='gamepad-transport'):
    root = Path(__file__).resolve().parent.parent
    relative = Path('packages/UIAP_HID/hardware/ch32v/1.2.15/cores/arduino')
    assert profile in ('gamepad-transport', 'gamepad-dpad')
    core = root / f'.local/{profile}-arduino-data' / relative
    baseline = root / '.local/gamepad-arduino-data' / relative
    work = root / '.local/host-tests' / profile
    work.mkdir(parents=True, exist_ok=True)
    config = (core / 'usb_config.h').read_text()
    # Baseline transport changes only the callback flag; DPad changes the descriptor
    # while retaining the exact transport C implementation.
    if profile == 'gamepad-dpad':
        transport = root / '.local/gamepad-transport-arduino-data' / relative
        assert (core / 'uiapusb.c').read_bytes() == (transport / 'uiapusb.c').read_bytes()
    else:
        assert config.replace('#define RV003USB_OTHER_CONTROL     1', '#define RV003USB_OTHER_CONTROL     0', 1) == (baseline / 'usb_config.h').read_text()
    for name in ['rv003usb.c', 'rv003usb.S', 'rv003usb.h']:
        assert (core / name).read_bytes() == (baseline / name).read_bytes()
    (work / 'tested_usb_config.h').write_text(config.replace('__attribute__((section(".rodata")))', ''))
    source = (core / 'uiapusb.c').read_text()
    block = '/* BEGIN PROJECT GAMEPAD:' + source.split('/* BEGIN PROJECT GAMEPAD:', 1)[1].split('/* END PROJECT GAMEPAD */', 1)[0]
    setter = extract_function(block, 'uiapgamepad_set')
    block = block.replace(setter, '\n'.join(line + ('\n    test_interrupt();' if ';' in line else '') for line in setter.splitlines()))
    routing = (core / 'rv003usb.c').read_text()
    block += '\n#define ENDPOINT0_SIZE 8\n'
    block += extract_function(routing, 'usb_pid_handle_in') + '\n'
    block += extract_function(routing, 'usb_pid_handle_data') + '\n'
    (work / 'tested_transport.h').write_text(block)
    # Suppress the upstream C router / descriptor initializer's host-only warnings.
    flags = ['-std=gnu11', '-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter',
             '-Wno-unused-but-set-parameter', '-Wno-sign-compare', '-Wno-missing-braces', '-O2']
    if os.environ.get('SNES_HOST_SANITIZERS') == '1':
        flags += ['-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer']
    binary = work / ('sanitized' if os.environ.get('SNES_HOST_SANITIZERS') == '1' else 'normal')
    subprocess.run([os.environ.get('CC', 'cc')] + flags + ['-DUIAP_GAMEPAD_HID', '-I', str(work), str(root / 'tests/gamepad_transport_test.c'), '-o', str(binary)], check=True)
    subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    main()
