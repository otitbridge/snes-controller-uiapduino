#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 otitbridge
set -euo pipefail
snes_project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
cd "$snes_project_dir"
snes_mode="${1:-neutral}"
case "$snes_mode" in
  neutral) snes_manual=0 ;;
  manual) snes_manual=1 ;;
  *) printf 'Usage: bash scripts/build_gamepad.sh [neutral|manual] [baseline|transport|dpad]\n' >&2; exit 2 ;;
esac
if [[ ! -x .local/bin/arduino-cli || ! -f .local/arduino-cli.yaml ]]; then
  printf 'Prepare the isolated Arduino environment described in docs/build.md.\n' >&2
  exit 1
fi
snes_sketch=gamepad_probe
snes_profile=gamepad
case "${2:-baseline}" in
  baseline) python3 scripts/prepare_gamepad_core.py ;;
  transport) snes_profile=gamepad-transport; python3 scripts/prepare_gamepad_core.py --transport ;;
  dpad) snes_profile=gamepad-dpad; snes_sketch=gamepad_dpad_probe; python3 scripts/prepare_gamepad_core.py --dpad ;;
  *) printf 'Second argument must be baseline, transport or dpad.\n' >&2; exit 2 ;;
esac
.local/bin/arduino-cli --config-file ".local/$snes_profile-arduino-cli.yaml" --no-color compile \
  --fqbn 'UIAP_HID:ch32v:CH32V003:pnum=V14,clock=48MHz_HSI,usb=gamepad,xserial=none,opt=oslto,dbg=none,rtlib=none,pwm=default,upload_method=uiapflash' \
  --build-property "compiler.cpp.extra_flags=-DUIAP_GAMEPAD_MANUAL=$snes_manual" \
  --build-path "$snes_project_dir/.local/build/$snes_profile-$snes_mode" \
  "firmware/$snes_sketch"
