#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check compiled HID descriptors, input mapping, and unchanged transport."""
import os
from pathlib import Path
import subprocess
from test_gamepad_transport import main as transport_test


def fields(data):
    page = size = count = minimum = maximum = bits = 0
    usages, result, collections = [], [], []
    lo = hi = None
    i = 0
    while i < len(data):
        prefix = data[i]; i += 1
        assert prefix != 0xfe
        n = (0, 1, 2, 4)[prefix & 3]
        value = int.from_bytes(data[i:i+n], 'little'); i += n
        kind, tag = (prefix >> 2) & 3, prefix >> 4
        if kind == 1:
            if tag == 0: page = value
            elif tag == 1: minimum = value
            elif tag == 2: maximum = value
            elif tag == 7: size = value
            elif tag == 9: count = value
            else: raise AssertionError('Unexpected global item')
        elif kind == 2:
            if tag == 0: usages.append(value)
            elif tag == 1: lo = value
            elif tag == 2: hi = value
            else: raise AssertionError('Unexpected local item')
        elif kind == 0:
            if tag == 10:
                assert not collections and (page, usages, value) == (1, [5], 1)
                collections.append(value)
            elif tag == 12:
                assert collections.pop() == 1
            elif tag == 8:
                assert collections == [1] and minimum == 0 and maximum == 1 and size == 1
                if value & 1:
                    result.extend([(bits+j, 'padding') for j in range(count)])
                else:
                    assert value == 2
                    actual = list(range(lo, hi+1)) if lo is not None else usages
                    assert len(actual) == count
                    result.extend([(bits+j, page, usage) for j, usage in enumerate(actual)])
                bits += size * count
            else: raise AssertionError('Unexpected main item')
            usages=[]; lo=hi=None
        else: raise AssertionError('Reserved item')
    assert i == len(data) and not collections and bits == 24
    return result


def main():
    root = Path(__file__).resolve().parent.parent
    core = root / '.local/gamepad-dpad-arduino-data/packages/UIAP_HID/hardware/ch32v/1.2.15/cores/arduino'
    work = root / '.local/host-tests/gamepad-dpad'
    work.mkdir(parents=True, exist_ok=True)
    config = (core / 'usb_config.h').read_text().replace('__attribute__((section(".rodata")))', '')
    (work / 'tested_usb_config.h').write_text(config)
    dump = work / 'dump.c'
    dump.write_text('#include <stdint.h>\n#include <stdio.h>\n#define INSTANCE_DESCRIPTORS\n'
                    '#include "tested_usb_config.h"\nint main(void) {\n'
                    'fwrite(device_descriptor,1,sizeof(device_descriptor),stdout);\n'
                    'fwrite(config_descriptor,1,sizeof(config_descriptor),stdout);\n'
                    'fwrite(gamepad_hid_desc,1,sizeof(gamepad_hid_desc),stdout); return 0; }\n')
    subprocess.run(['cc', '-DUIAP_GAMEPAD_HID', str(dump), '-o', str(work / 'dump')], check=True)
    data = subprocess.check_output([str(work / 'dump')])
    device, config, report = data[:18], data[18:52], data[52:]
    assert device == bytes([18,1,0x10,1,0,0,0,8,9,0x12,4,0xd0,0,1,1,2,3,1])
    assert config == bytes([9,2,34,0,1,1,0,0x80,0x64,9,4,0,0,1,3,0,0,0,
                            9,0x21,0x11,1,0,1,0x22,len(report),0,7,5,0x81,3,3,0,10])
    expected = [(0,1,0x90),(1,1,0x91),(2,1,0x93),(3,1,0x92)]
    expected += [(i,'padding') for i in range(4,8)] + [(8,12,0x223)]
    expected += [(i,'padding') for i in range(9,16)]
    expected += [(16+i,9,i+1) for i in range(8)]
    assert fields(report) == expected
    print('PASS: compiled descriptor, DPad/Home/button offsets, padding, identity and endpoint')
    (work / 'uiapusb.h').write_bytes((core / 'uiapusb.h').read_bytes())
    flags = ['-std=c++14','-Wall','-Wextra','-Werror','-pedantic','-O2']
    if os.environ.get('SNES_HOST_SANITIZERS') == '1':
        flags += ['-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer']
    for manual in (0,1):
        binary = work / f'probe-{manual}'
        subprocess.run(['c++'] + flags + ['-DUIAP_GAMEPAD_HID',f'-DUIAP_GAMEPAD_MANUAL={manual}',
            '-I',str(work),'-I',str(root/'tests/fakes'),str(root/'tests/gamepad_dpad_probe_test.cpp'),
            '-x','c++',str(root/'firmware/gamepad_dpad_probe/gamepad_dpad_probe.ino'),'-o',str(binary)],check=True)
        subprocess.run([str(binary)],check=True)
    transport_test('gamepad-dpad')


if __name__ == '__main__':
    main()
