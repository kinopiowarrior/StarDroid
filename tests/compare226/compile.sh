#!/bin/bash
set -e
w="$(dirname "$0")"
name=$1
src=$2
[ -f "$w/smacker.o" ] || gcc -O2 -c vendor/libsmacker/smacker.c -o "$w/smacker.o"
.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++ --target=x86_64-linux-gnu --sysroot=/ -stdlib=libstdc++ --gcc-toolchain=/usr -fuse-ld=bfd -Wno-everything -std=c++17 -O0 -g0 -pthread -ffunction-sections -fdata-sections -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE -DOPENBW_NO_SDL_MIXER -Itests -Inative -Inative-engine -Inative-engine/ui -Inative-engine/web "$src" native/generated/wasm_backend.cpp "$w/smacker.o" -Wl,--gc-sections -o "$w/$name" >"$w/$name.log" 2>&1 || { head -20 "$w/$name.log";exit 1; }
"$w/$name" "$w/input" >"$w/$name.out" 2>&1 || { tail "$w/$name.out";exit 1; }
tail -3 "$w/$name.out"
