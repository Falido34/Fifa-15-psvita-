#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
test_cc="$(command -v clang)"
test_cxx="$(command -v clang++)"
out="$root/build/nonlocal-dispatch-test"
mkdir -p "$out"
"$test_cc" -std=c99 -O1 -fPIC -I runtime/arm -shared tests/nonlocal_dispatch_guest.c runtime/arm/arc_dll.c -o "$out/guest.so"
"$test_cxx" -std=c++20 -O1 -I runtime/arm tests/nonlocal_dispatch_test.cpp -ldl -o "$out/runner"
"$out/runner" "$out/guest.so"