#!/bin/bash
# Builds web/halo.wasm from the plugin's own engine with clang + the WASI sysroot.
# Usage: web/build-wasm.sh [wasi-sysroot-dir] [libclang_rt.builtins-wasm32.a]
# CI downloads both from https://github.com/WebAssembly/wasi-sdk/releases (wasi-sdk-25).
set -euo pipefail
cd "$(dirname "$0")/.."
SYSROOT="${1:-wasi/wasi-sysroot-25.0}"
BUILTINS="${2:-wasi/libclang_rt.builtins-wasm32-wasi-25.0/libclang_rt.builtins-wasm32.a}"
"${CLANG:-clang++}" --target=wasm32-wasi --sysroot="$SYSROOT" -O3 -std=c++17 -fno-exceptions -fno-rtti \
  -mexec-model=reactor -nodefaultlibs -ISource -ISource/dsp \
  web/wasm/halo_wasm.cpp -o web/halo.wasm \
  -lc++ -lc++abi -lc "$BUILTINS" -Wl,--strip-all -Wl,--export=malloc -Wl,--export=free
ls -l web/halo.wasm
