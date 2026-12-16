#!/usr/bin/env bash
set -euo pipefail
HERE="$(cd "$(dirname "$0")/.." && pwd)"; cd "$HERE"
if [ -n "${ANDROID_NDK:-}" ]; then
  HOST=linux-x86_64; [ -x "$ANDROID_NDK/toolchains/llvm/prebuilt/$HOST/bin/clang" ] || HOST=windows-x86_64
  TC="$ANDROID_NDK/toolchains/llvm/prebuilt/$HOST/bin"; TARGET=(--target=aarch64-linux-android28)
elif command -v aarch64-linux-android-clang >/dev/null 2>&1; then
  TC="$(dirname "$(command -v aarch64-linux-android-clang)")"; TARGET=(--target=aarch64-linux-android28)
else echo 'Defina ANDROID_NDK ou instale a toolchain Android ARM64 no Termux.' >&2; exit 1; fi
CC="$TC/clang"; STRIP="$TC/llvm-strip"; [ -x "$CC" ] || CC="$(command -v aarch64-linux-android-clang)"
OUT=build/android; mkdir -p "$OUT/lib" build/lib
printf '{ global: arc_bind; arc_get_table; arc_get_module_name; arc_get_module; arc_get_segments; arc_hook; local: *; };\n' > "$OUT/exports.map"
MODS=("$@"); [ ${#MODS[@]} -gt 0 ] || MODS=(libc libface libfios2 libsmart libult eboot)
for m in "${MODS[@]}"; do
  gen="generated/${m}_linked"; [ "$m" != eboot ] || gen="generated/eboot_linked_noreturn"; [ -d "$gen" ] || gen="generated/${m}_linked"
  [ -d "$gen" ] || { echo "diretório gerado ausente: $gen"; exit 1; }
  obj="$HERE/$OUT/obj-$m"; so="$HERE/$OUT/lib/libvt_$m.so"; mkdir -p "$obj"
  cp runtime/arm/arc_runtime.c runtime/arm/arc_dll.c "$gen/"
  export CC OBJ="$obj" TARGET_FLAGS="${TARGET[*]}"
  CFLAGS="${TARGET[*]} -c -fPIC ${OPT:--O1} -w -fwrapv -fno-strict-aliasing -ffp-contract=off -fno-math-errno -fvisibility=hidden -ffunction-sections -I$HERE/runtime/arm"
  export CFLAGS
  (cd "$gen" && find . -maxdepth 1 -name '*.c' -print0 | xargs -0 -P "${JOBS:-2}" -I{} sh -c '
    f="${1#./}"; o="$OBJ/${f%.c}.o"
    [ -e "$o" ] && [ "$o" -nt "$f" ] && [ -z "${REFAZ:-}" ] && exit 0
    $CC $CFLAGS "$f" -o "$o" 2>"${o%.o}.err" || { echo "FALHOU $f"; head -n 12 "${o%.o}.err"; exit 255; }
  ' _ {})
  [ "$(find "$gen" -maxdepth 1 -name '*.c' | wc -l)" -eq "$(find "$obj" -maxdepth 1 -name '*.o' | wc -l)" ] || { echo "objetos incompletos: $m"; exit 1; }
  "$CC" "${TARGET[@]}" -shared -fPIC -o "$so" "$obj"/*.o -Wl,--version-script="$OUT/exports.map" -Wl,-soname,"libvt_$m.so" -Wl,--gc-sections -Wl,-z,max-page-size=16384 -Wl,-z,noexecstack -Wl,--no-undefined -lm
  "$STRIP" --strip-unneeded "$so"; cp -f "$so" build/lib/; echo "$m: $(du -h "$so" | cut -f1)"
done
echo 'módulos Android prontos em build/lib/'