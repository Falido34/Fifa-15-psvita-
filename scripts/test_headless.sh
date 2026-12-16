#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
root="$PWD"; run="$root/build/headless-run"
cd "$run"
export LD_LIBRARY_PATH="$run/host-libs:/system/lib64"
export VITART_HEADLESS=1 VITART_VULKAN=1 VITART_VK_SCALE=1 VITART_SPV_DIR="${VITART_SPV_DIR:-$run/shaders}" VITART_VK_DUMP="${VITART_VK_DUMP:-300}" VITART_VK_DUMP_PREFIXO="./"
export VITART_VK_LIBDIR="$root/build/lib/" VITART_PRESENT_RP=0
unset VITART_VK_CPU_ATTRS
timeout -k 2 "${1:-35}" "$root/build/fifa15_headless" --app "$run/game" --data "$run/data" --hle-vars "$root/android/app/src/main/assets/link.hlevars.txt" --log "$run/vitart.log" "${VITART_HEADLESS_EBOOT:-$root/build/lib/libvt_eboot.so}" "$root/build/lib/libvt_libc.so" "$root/build/lib/libvt_libface.so" "$root/build/lib/libvt_libfios2.so" "$root/build/lib/libvt_libsmart.so" "$root/build/lib/libvt_libult.so"