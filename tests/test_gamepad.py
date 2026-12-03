#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 otitbridge
"""Check the actual gamepad descriptors, core callbacks and probe sketch on host."""
import os
from pathlib import Path
import subprocess

from test_core_keyboard import extract_function


def main():
    root = Path(__file__).resolve().parent.parent
    core = root / '.local/gamepad-arduino-data/packages/UIAP_HID/hardware/ch32v/1.2.15/cores/arduino'
    if not core.is_dir():
        raise SystemExit('Run python3 scripts/prepare_gamepad_core.py first')
    work = root / '.local/host-tests/gamepad'
    work.mkdir(parents=True, exist_ok=True)
    # ELF section names are not valid on Mach-O. Only remove the placement
    # attribute for the host build; descriptor bytes/macros remain unchanged.
    config = (core / 'usb_config.h').read_text().replace('__attribute__((section(".rodata")))', '')
    (work / 'tested_usb_config.h').write_text(config)
    source = (core / 'uiapusb.c').read_text()
    block = source.split('/* BEGIN PROJECT GAMEPAD:', 1)[1].split('/* END PROJECT GAMEPAD */', 1)[0]
    block = '/* BEGIN PROJECT GAMEPAD:' + block
    writer = extract_function(block, 'uiapgamepad_set')
    instrumented = '\n'.join(line + ('\n    test_interrupt();' if ';' in line else '')
                             for line in writer.splitlines())
    block = block.replace(writer, instrumented)
    routing = (core / 'rv003usb.c').read_text()
    routing = routing[routing.index('if( reqShl == (0x0921>>1) )'):
                      routing.index('if( reqShl == (0x0680>>1) )')]
    block += '\nstatic void dispatch_report(struct usb_endpoint *e, unsigned request, int wLength, uint32_t wvi) {\n'
    block += 'unsigned reqShl = request >> 1;\n' + routing + '{}\n}\n'
    (work / 'tested_gamepad.h').write_text(block)
    flags = ['-Wall', '-Wextra', '-Werror', '-O2']
    if os.environ.get('SNES_HOST_SANITIZERS') == '1':
        flags += ['-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer']
    binary = work / 'core'
    subprocess.run([os.environ.get('CC', 'cc'), '-std=gnu11'] + flags + [
        '-Wno-missing-braces', '-DUIAP_GAMEPAD_HID', '-I', str(core), '-I', str(work),
        str(root / 'tests/gamepad_core_test.c'), '-o', str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
    for manual in (0, 1):
        binary = work / f'probe-{manual}'
        subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++14', '-pedantic'] + flags + [
            '-DUIAP_GAMEPAD_HID', f'-DUIAP_GAMEPAD_MANUAL={manual}',
            '-I', str(root / 'tests/fakes'), '-I', str(core),
            str(root / 'tests/gamepad_probe_test.cpp'), '-x', 'c++',
            str(root / 'firmware/gamepad_probe/gamepad_probe.ino'), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    main()
