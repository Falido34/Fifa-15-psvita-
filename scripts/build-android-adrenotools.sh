#!/usr/bin/env bash
# Build ARM64 do AdrenoTools + hooks + loader Vulkan selecionável.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
PREFIX="${PREFIX:-/data/data/com.termux/files/usr}"
TC="${TC:-$PREFIX/bin}"
CC="$TC/aarch64-linux-android-clang"
CXX="$TC/aarch64-linux-android-clang++"
NM="$TC/llvm-nm"
STRIP="$TC/llvm-strip"
TARGET="--target=aarch64-linux-android28"
SRC="third_party/adrenotools"
OBJ="build/adrenotools-obj"
OUT="build/lib"
mkdir -p "$OBJ" "$OUT"
for x in "$CC" "$CXX" "$NM"; do [ -x "$x" ] || { echo "Ferramenta ausente: $x" >&2; exit 1; }; done
CF="$TARGET -O2 -fPIC -I$SRC -I$SRC/include -I$SRC/lib/linkernsbypass -I$SRC/src -I$SRC/src/hook"
# Reuse the isolated, tested ARM64 AdrenoTools dependency bundle if present.
# The Vulkan shim below is still generated from this FIFA 15 runtime.
BUNDLE="$ROOT/third_party/adrenotools-validated/arm64-v8a"
if [ -f "$BUNDLE/SHA256SUMS" ]; then
  (cd "$BUNDLE"; sha256sum -c SHA256SUMS)
  for n in libadrenotools.so libhook_impl.so libmain_hook.so libfile_redirect_hook.so libgsl_alloc_hook.so libc++_shared.so; do
    cp "$BUNDLE/$n" "$OUT/$n"
  done
else
# A liblinkernsbypass é incorporada em adrenotools e hook_impl.
"$CXX" $CF -std=c++20 -c "$SRC/lib/linkernsbypass/android_linker_ns.cpp" -o "$OBJ/android_linker_ns.o"
"$CXX" $CF -std=c++20 -c "$SRC/lib/linkernsbypass/elf_soname_patcher.cpp" -o "$OBJ/elf_soname_patcher.o"
LINKOBJ=("$OBJ/android_linker_ns.o" "$OBJ/elf_soname_patcher.o")
"$CXX" $CF -std=c++20 -c "$SRC/src/driver.cpp" -o "$OBJ/driver.o"
"$CXX" $CF -std=c++20 -c "$SRC/src/bcenabler.cpp" -o "$OBJ/bcenabler.o"
"$CXX" $TARGET -shared -fPIC -static-libstdc++ -Wl,-z,max-page-size=16384 -Wl,-soname,libadrenotools.so \
  -o "$OUT/libadrenotools.so" "$OBJ/driver.o" "$OBJ/bcenabler.o" "${LINKOBJ[@]}" -landroid -llog -ldl
# Hook implementation + quatro bibliotecas de hook exigidas pelo loader isolado do Android.
"$CXX" $CF -std=c++20 -c "$SRC/src/hook/hook_impl.cpp" -o "$OBJ/hook_impl.o"
"$CXX" $TARGET -shared -fPIC -static-libstdc++ -Wl,-z,max-page-size=16384 -Wl,-soname,libhook_impl.so \
  -o "$OUT/libhook_impl.so" "$OBJ/hook_impl.o" "${LINKOBJ[@]}" -landroid -llog -ldl
"$CC" $CF -c "$SRC/src/hook/main_hook.c" -o "$OBJ/main_hook.o"
"$CC" $CF -c "$SRC/src/hook/file_redirect_hook.c" -o "$OBJ/file_redirect_hook.o"
"$CC" $CF -c "$SRC/src/hook/gsl_alloc_hook.c" -o "$OBJ/gsl_alloc_hook.o"
"$CC" $TARGET -shared -fPIC -Wl,-z,global -Wl,-z,max-page-size=16384 -Wl,-soname,libmain_hook.so -o "$OUT/libmain_hook.so" "$OBJ/main_hook.o" -L"$OUT" -lhook_impl -landroid -llog -ldl
"$CC" $TARGET -shared -fPIC -Wl,-z,global -Wl,-z,max-page-size=16384 -Wl,-soname,libfile_redirect_hook.so -o "$OUT/libfile_redirect_hook.so" "$OBJ/file_redirect_hook.o" -L"$OUT" -lhook_impl -landroid -llog -ldl
"$CC" $TARGET -shared -fPIC -Wl,-z,global -Wl,-z,max-page-size=16384 -Wl,-soname,libgsl_alloc_hook.so -o "$OUT/libgsl_alloc_hook.so" "$OBJ/gsl_alloc_hook.o" -L"$OUT" -lhook_impl -landroid -llog -ldl
fi
# O libvulkan.so do APK exporta trampolins para todas as funções Vulkan usadas pelo runtime.
# A tabela é gerada do ELF final de libvitart.so para não deixar símbolos importados de fora.
VITART="$OUT/libvitart.so"
[ -f "$VITART" ] || VITART="$OUT/libvitart.so"
[ -f "$VITART" ] || { echo "libvitart.so ainda não existe; rode o build do runtime antes." >&2; exit 1; }
"$NM" -D --undefined-only "$VITART" | awk '{print $NF}' | grep '^vk[A-Z]' | sort -u > "$OBJ/vk-symbols.txt"
grep -qx 'vkGetInstanceProcAddr' "$OBJ/vk-symbols.txt" || echo vkGetInstanceProcAddr >> "$OBJ/vk-symbols.txt"
python - "$OBJ/vk-symbols.txt" "$OBJ/vkshim_names.h" "$OBJ/vkshim_stubs.S" <<'PY'
import sys
names = [x.strip() for x in open(sys.argv[1]) if x.strip()]
with open(sys.argv[2], "w") as f:
    f.write("#pragma once\nstatic const char *const kVkshimNames[] = {\n")
    for n in names: f.write('    "' + n + '",\n')
    f.write("};\n#define kVkshimCount (sizeof(kVkshimNames)/sizeof(kVkshimNames[0]))\n")
with open(sys.argv[3], "w") as f:
    f.write(".text\n.p2align 2\n.extern g_vkshim\n")
    for i, n in enumerate(names):
        f.write(f".global {n}\n.type {n}, %function\n{n}:\n")
        f.write("  adrp x16, g_vkshim\n")
        f.write("  add x16, x16, :lo12:g_vkshim\n")
        f.write(f"  ldr x16, [x16, #{i*8}]\n  br x16\n.size {n}, .-{n}\n")
PY
"$CC" $TARGET -O2 -fPIC -I"$OBJ" -I"$SRC/include" -c runtime/vkshim/vkshim.c -o "$OBJ/vkshim.o"
"$CC" $TARGET -fPIC -c "$OBJ/vkshim_stubs.S" -o "$OBJ/vkshim_stubs.o"
"$CC" $TARGET -shared -fPIC -Wl,-z,max-page-size=16384 -Wl,-soname,libvulkan.so \
  -o "$OUT/libvulkan.so" "$OBJ/vkshim.o" "$OBJ/vkshim_stubs.o" -landroid -llog -ldl
"$STRIP" --strip-unneeded "$OUT"/libadrenotools.so "$OUT"/libhook_impl.so "$OUT"/libmain_hook.so "$OUT"/libfile_redirect_hook.so "$OUT"/libgsl_alloc_hook.so "$OUT"/libvulkan.so
echo "AdrenoTools completo compilado:"
ls -lh "$OUT"/lib{adrenotools,hook_impl,main_hook,file_redirect_hook,gsl_alloc_hook,vulkan}.so
echo "Vulkan exports: $(wc -l < "$OBJ/vk-symbols.txt")"