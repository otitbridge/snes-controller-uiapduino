#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Build only. The two images are for different programming modes.
set -euo pipefail
cd "$(dirname "$0")/.."
project="$PWD"
controller="${1:-n64}"
case "$controller" in
  n64) sketch=n64_probe; cpp_mode=-DUIAP_N64_GAMEPAD=1; c_mode="$cpp_mode -DUIAP_UID_SERIAL=1" ;;
  sfc) sketch=snes_controller; cpp_mode=-DSNES_SFC_GAMEPAD=1; c_mode=-DUIAP_UID_SERIAL=1 ;;
  *) echo "Expected n64 or sfc" >&2; exit 2 ;;
esac
out="$project/.local/build/$controller-usb-update"
cache="$project/.local/upstream"
revision=7ae2940676df0e1dcdad906ea7b1c9fff6c0b971
source_dir="$cache/rv003usb-$revision"
compiler="$project/.local/arduino-data/packages/UIAP_HID/tools/xpack-riscv-none-elf-gcc/14.2.0-2/bin/riscv-none-elf"
if [[ ! -x "$compiler-gcc" || ! -x .local/bin/arduino-cli ]]; then
  echo 'Run bash scripts/setup_arduino.sh first.' >&2
  exit 1
fi
python3 scripts/prepare_gamepad_core.py --powera
mkdir -p "$out" "$cache"
work="$(mktemp -d "$out/work.XXXXXX")"
trap 'rm -rf "$work"' EXIT
if [[ ! -d "$source_dir" ]]; then
  git clone --quiet --no-checkout https://github.com/YuukiUmeta-UIAP/rv003usb.git "$work/upstream"
  git -C "$work/upstream" checkout --quiet --detach "$revision"
  git -C "$work/upstream" submodule update --init --depth 1 ch32v003fun
  mv "$work/upstream" "$source_dir"
fi
# Always derive sources from committed objects, including on subsequent builds.
mkdir -p "$work/src"
git -C "$source_dir" archive "$revision" bootloader lib rv003usb | tar -x -C "$work/src"
sdk_revision="$(git -C "$source_dir" rev-parse "$revision:ch32v003fun")"
mkdir -p "$work/src/ch32v003fun"
git -C "$source_dir/ch32v003fun" archive "$sdk_revision" ch32fun extralibs | tar -x -C "$work/src/ch32v003fun"
(cd "$work/src" && patch -s -p1 < "$project/patches/rv003usb-v14-user-updater.patch")
loader="$project/firmware/usb_updater"
(
  cd "$work/src/bootloader"
  "$compiler-gcc" -march=rv32ec_zicsr -mabi=ilp32e -Os -flto -msmall-data-limit=8 \
    -ffunction-sections -fdata-sections -nostdlib -static-libgcc \
    -DCH32V003 -DBOOTLOADER_KEEP_PORT_CFG -I. -I../lib -I../rv003usb \
    -I../ch32v003fun/ch32fun -I../ch32v003fun/extralibs -Wl,--gc-sections \
    -T "$loader/user-flash.ld" "$loader/entry.S" bootloader.c ../rv003usb/rv003usb.S \
    -o "$work/updater.elf"
)
"$compiler-objcopy" -O binary "$work/updater.elf" "$work/updater.bin"
cpp_flags="$(python3 - "$work/updater.bin" <<'PY'
import hashlib, pathlib, sys, zlib
code = pathlib.Path(sys.argv[1]).read_bytes()
# Updating the resident code itself requires a new initial install.
if hashlib.sha256(code).hexdigest() != "b07b3a32d572b91221b9c0465c862112fb60571b54d4509f735c7e558577ee0c":
    sys.exit("Resident updater differs from the version installed by this build")
if not 0 < len(code) <= 2048:
    sys.exit("Updater exceeds its reserved flash")
print(f"-DUIAP_UPDATE_BYTES={len(code)} -DUIAP_UPDATE_CRC32=0x{zlib.crc32(code):08x}U")
PY
)"
cp -R "firmware/$sketch" "$work/$sketch"
cp "$loader/gamepad_update.h" "$work/$sketch/"
.local/bin/arduino-cli --config-file .local/gamepad-powera-arduino-cli.yaml --no-color compile \
  --fqbn 'UIAP_HID:ch32v:CH32V003:pnum=V14,clock=48MHz_HSI,usb=gamepad,xserial=none,opt=oslto,dbg=none,rtlib=none,pwm=default,upload_method=uiapflash' \
  --build-property "compiler.cpp.extra_flags=$cpp_mode $cpp_flags" \
  --build-property "compiler.c.extra_flags=$c_mode" \
  --build-path "$work/app" "$work/$sketch"
python3 - "$work/app/$sketch.ino.bin" "$work" "$controller" <<'PY'
import pathlib, sys
app = pathlib.Path(sys.argv[1]).read_bytes()
work = pathlib.Path(sys.argv[2])
limit = 14336
if not 0 < len(app) <= limit:
    sys.exit("Gamepad exceeds the 14 KiB update partition")
(work / f"{sys.argv[3]}-install.bin").write_bytes(app.ljust(limit, b"\xff") + (work / "updater.bin").read_bytes())
(work / f"{sys.argv[3]}-update.bin").write_bytes(app)
PY
mv "$work/$controller-install.bin" "$work/$controller-update.bin" "$out/"
(cd "$out" && shasum -a 256 "$controller-install.bin" "$controller-update.bin")
