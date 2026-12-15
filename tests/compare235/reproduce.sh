#!/usr/bin/env bash
# Run from a prepared 1.9.54 tree on Linux. Use the pinned NDK host clang.
# Optional second argument enables the PC reference in Python Unicorn.
set -euo pipefail
data="$(realpath "${1:?Supply the directory containing the classic MPQs}")"
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
python3 tests/create_powerups111.py --output-dir "$work/maps"
compiler=.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++
gcc -O2 -c vendor/libsmacker/smacker.c -o "$work/smacker.o"
"$compiler" --target=x86_64-linux-gnu --sysroot=/ -stdlib=libstdc++ --gcc-toolchain=/usr -fuse-ld=bfd \
    -Wno-everything -std=c++17 -O1 -g0 -pthread -ffunction-sections -fdata-sections \
    -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE -DOPENBW_NO_SDL_MIXER \
    -Itests -Inative -Inative-engine -Inative-engine/ui -Inative-engine/web \
    tests/compare235/moving235.cpp native/generated/wasm_backend.cpp "$work/smacker.o" \
    -Wl,--gc-sections -o "$work/moving"
"$work/moving" "$data" "$work/maps"
if [[ $# -ge 2 ]]; then
    python3 tests/compare235/art.py "$2"
fi
