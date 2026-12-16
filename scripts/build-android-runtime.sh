#!/usr/bin/env bash
set -euo pipefail
HERE="$(cd "$(dirname "$0")/.." && pwd)"; cd "$HERE"
if [ -n "${ANDROID_NDK:-}" ]; then
  HOST=linux-x86_64; [ -x "$ANDROID_NDK/toolchains/llvm/prebuilt/$HOST/bin/clang++" ] || HOST=windows-x86_64
  TC="$ANDROID_NDK/toolchains/llvm/prebuilt/$HOST/bin"; TARGET=(--target=aarch64-linux-android28)
elif command -v aarch64-linux-android-clang++ >/dev/null 2>&1; then
  TC="$(dirname "$(command -v aarch64-linux-android-clang++)")"; TARGET=(--target=aarch64-linux-android28)
else echo 'Defina ANDROID_NDK ou instale a toolchain Android ARM64 no Termux.' >&2; exit 1; fi
CXX="$TC/clang++"; CC="$TC/clang"; STRIP="$TC/llvm-strip"
[ -x "$CXX" ] || CXX="$(command -v aarch64-linux-android-clang++)"
[ -x "$CC" ] || CC="$(command -v aarch64-linux-android-clang)"
OBJ=build/rt_obj; mkdir -p "$OBJ" build/lib
INC=(-I_deps/Vulkan-Headers/include -Iruntime/arm -Iruntime/vitart -Ithird_party/libatrac9/src -Ithird_party/stb -Ithird_party/font8x8 -Ithird_party/ffmpeg-android/include)
FLAGS=("${TARGET[@]}" -std=c++20 "${OPT:--O1}" -fPIC -w -include runtime/vitart/plat.h -ffunction-sections -fdata-sections "${INC[@]}")
SRC=(); for f in runtime/vitart/*.cpp runtime/vitart/android/*.cpp games/fifa15/*.cpp; do
  case "$f" in */gxm_d3d11.cpp|*/gxm_window.cpp|*/host_input.cpp|runtime/vitart/trophy_banner.cpp|runtime/vitart/video_hd.cpp) continue;; esac
  SRC+=("$f")
done
export CXX CC OBJ OPT
printf '%s\n' "${SRC[@]}" | xargs -P "${JOBS:-2}" -I{} sh -c '
  f="$1"; o="$OBJ/$(basename "$f" .cpp).o"
  [ -e "$o" ] && [ "$o" -nt "$f" ] && [ -z "${REFAZ:-}" ] && exit 0
  "$CXX" '"${TARGET[*]}"' -DVK_USE_PLATFORM_ANDROID_KHR -I_deps/Vulkan-Headers/include -std=c++20 "${OPT:--O1}" -fPIC -w -include runtime/vitart/plat.h -ffunction-sections -fdata-sections -Iruntime/arm -Iruntime/vitart -Ithird_party/libatrac9/src -Ithird_party/stb -Ithird_party/font8x8 -Ithird_party/ffmpeg-android/include -c "$f" -o "$o" || { echo "FALHOU $f"; exit 255; }
' _ {}
for c in third_party/libatrac9/src/*.c; do o="$OBJ/at9_$(basename "${c%.c}").o"; [ -e "$o" ] && [ "$o" -nt "$c" ] || "$CC" "${TARGET[@]}" -std=c99 -O2 -fPIC -w -c "$c" -o "$o"; done
"$CC" "${TARGET[@]}" -std=c99 -O2 -fPIC -w -c runtime/vitart/android/iconv_compat.c -o "$OBJ/iconv_compat.o"
VK_LINK=(-lvulkan)
# Termux Vulkan loader is desktop-oriented and may lack Android WSI symbols.
if [ -z "${ANDROID_NDK:-}" ] && [ -f /system/lib64/libvulkan.so ]; then VK_LINK=(/system/lib64/libvulkan.so); fi
"$CXX" "${TARGET[@]}" -shared -fPIC -static-libstdc++ -o build/lib/libvitart.so "$OBJ"/*.o \
  -Wl,--gc-sections -Wl,--no-undefined -Wl,-z,max-page-size=16384 -Wl,-soname,libvitart.so \
  third_party/ffmpeg-android/lib/libavformat.a third_party/ffmpeg-android/lib/libavcodec.a \
  third_party/ffmpeg-android/lib/libswresample.a third_party/ffmpeg-android/lib/libswscale.a \
  third_party/ffmpeg-android/lib/libavutil.a -L"${PREFIX:-/nonexistent}/lib" -liconv -lz "${VK_LINK[@]}" -laaudio -landroid -llog -ldl -lm
"$STRIP" --strip-unneeded build/lib/libvitart.so
# Android não fornece libz.so.1 com esse SONAME. Empacotar zlib junto ao app
# e apontar a dependência para o nome de biblioteca distribuído no APK.
if [ -f "${PREFIX:-}/lib/libz.so.1.4" ]; then
  cp "${PREFIX}/lib/libz.so.1.4" build/lib/libz.so
  "$TC/patchelf" --set-soname libz.so build/lib/libz.so
  "$TC/patchelf" --replace-needed libz.so.1 libz.so build/lib/libvitart.so
else
  echo "ERRO: zlib não encontrada em ${PREFIX:-}/lib/libz.so.1.4" >&2; exit 1
fi
# FFmpeg foi compilado com suporte a iconv; empacotar a implementação Android do Termux.
if [ -f "${PREFIX:-}/lib/libiconv.so" ]; then
  mkdir -p reference/android/app/src/main/jniLibs/arm64-v8a
  cp "${PREFIX}/lib/libiconv.so" reference/android/app/src/main/jniLibs/arm64-v8a/libiconv.so
fi
echo "pronto: build/lib/libvitart.so ($(du -h build/lib/libvitart.so | cut -f1))"
bash "$HERE/scripts/build-android-adrenotools.sh"