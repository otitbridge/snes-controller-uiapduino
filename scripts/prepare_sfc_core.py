#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 otitbridge
"""Create a verified, project-local patched core; retain the installed original."""

import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def files(directory):
    return {p.relative_to(directory): p for p in directory.rglob('*') if p.is_file()}


def main(profile='sfc'):
    if profile not in ('sfc', 'gamepad', 'gamepad-transport', 'gamepad-dpad', 'gamepad-powera'):
        raise ValueError('Unknown core profile')
    root = Path(__file__).resolve().parent.parent
    subprocess.run(['python3', str(root / 'scripts/verify_arduino_core.py')], check=True)
    data = root / '.local/arduino-data'
    derived = root / f'.local/{profile}-arduino-data'
    rel = Path('packages/UIAP_HID/hardware/ch32v/1.2.15')
    original = data / rel
    target = derived / rel
    patches = [root / 'patches/uiap-1.2.15-coherent-keyboard.patch',
               root / 'patches/uiap-1.2.15-input-get-report.patch']
    manifest_path = root / f'.local/{profile}-core-manifest.json'
    permitted = {Path('cores/arduino/uiapusb.c'), Path('cores/arduino/uiapusb.h'),
                 Path('cores/arduino/usb_config.h')}
    if profile in ('gamepad', 'gamepad-transport', 'gamepad-dpad', 'gamepad-powera'):
        patches = [root / 'patches/uiap-1.2.15-gamepad.patch']
        permitted.add(Path('boards.txt'))
        if profile in ('gamepad-transport', 'gamepad-dpad', 'gamepad-powera'):
            patches.append(root / 'patches/uiap-1.2.15-gamepad-transport.patch')
        if profile == 'gamepad-dpad':
            patches.append(root / 'patches/uiap-1.2.15-gamepad-dpad.patch')

        if profile == 'gamepad-powera':
            patches.append(root / 'patches/uiap-1.2.15-gamepad-powera.patch')
            patches.append(root / 'patches/uiap-1.2.15-gamepad-uid.patch')

    with tempfile.TemporaryDirectory(prefix=f'{profile}-core-', dir=root / '.local') as temp:
        prepared = Path(temp) / 'platform'
        shutil.copytree(original, prepared)
        for patch in patches:
            subprocess.run(['patch', '-p1', '--batch', '--forward', '--fuzz=0',
                            '-i', str(patch)], cwd=prepared, check=True)
        before, after = files(original), files(prepared)
        if before.keys() != after.keys():
            raise SystemExit('Unexpected files in the derived core')
        changed = {p for p in before if before[p].read_bytes() != after[p].read_bytes()}
        if changed != permitted:
            raise SystemExit('Unexpected derived-core changes: ' + str(changed))
        if target.exists():
            if not manifest_path.is_file():
                raise SystemExit('Refusing to replace an unmarked derived core')
            existing = files(target)
            identical = existing.keys() == after.keys() and all(
                existing[p].read_bytes() == after[p].read_bytes() for p in after)
            if not identical:
                shutil.rmtree(target)
                shutil.copytree(prepared, target)
        else:
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copytree(prepared, target)

    # Share only installed tools and index metadata, never a writable core tree.
    for source in list(data.glob('*.json')) + list(data.glob('*.sig')) + [
            data / 'packages/builtin', data / 'packages/UIAP_HID/tools']:
        link = derived / source.relative_to(data)
        link.parent.mkdir(parents=True, exist_ok=True)
        if not link.exists():
            link.symlink_to(source, target_is_directory=source.is_dir())

    config = json.loads((root / '.local/arduino-cli.yaml').read_text())
    config['directories']['data'] = str(derived)
    config['directories']['user'] = str(root / f'.local/{profile}-sketchbook')
    config['build_cache']['path'] = str(root / f'.local/{profile}-arduino-cache')
    (root / f'.local/{profile}-arduino-cli.yaml').write_text(json.dumps(config, indent=2) + '\n')
    manifest = {
        'base_package': 'UIAP_HID:ch32v@1.2.15',
        'source_commit': '9471a150c9837c9055ef62ef759a1a593eddf1b1',
        'patches': [{'path': str(patch.relative_to(root)), 'sha256': sha(patch)}
                    for patch in patches],
        'unchanged_files': len(before) - len(changed),
        'changed_files': {str(p): {'original_sha256': sha(original / p),
                                 'patched_sha256': sha(target / p)}
                          for p in sorted(changed)},
    }
    manifest_path.write_text(json.dumps(manifest, indent=2) + '\n')
    print(f'PASS: dedicated {profile} core has exactly {len(changed)} patched files; original core retained')


if __name__ == '__main__':
    main()
