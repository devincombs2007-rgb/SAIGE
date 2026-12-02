#!/usr/bin/env bash
# Builds saige_web.wasm from the engine's own sources (clang 18 + wasm-ld + a wasm32-wasi sysroot with libc++), then bundles the game into single HTML files.
# Ubuntu 24.04: apt-get install clang lld wasi-libc libc++-18-dev-wasm32 libc++abi-18-dev-wasm32 libclang-rt-18-dev-wasm32
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
out="${1:-$here/build}"
mkdir -p "$out"
sources=(src/vehicle.cpp src/static_collision.cpp src/oriented_box.cpp src/wheel_contact.cpp src/capsule_sweep.cpp src/capsule_triangle.cpp)
clang++ --target=wasm32-wasi --sysroot=/usr -std=c++20 -O2 -DNDEBUG -I"$root/include" \
    -mexec-model=reactor -Wl,--strip-all -Wl,-z,stack-size=1048576 \
    "${sources[@]/#/$root/}" "$here/saige_web.cpp" -o "$out/saige_web.wasm"
python3 "$here/bundle.py" "$here/index.html" "$out/saige_web.wasm" "$out/saige-drive.html"
python3 "$here/bundle.py" --standalone "$here/index.html" "$out/saige_web.wasm" "$out/saige-drive-standalone.html"
echo "built $out/saige-drive.html and saige-drive-standalone.html"
