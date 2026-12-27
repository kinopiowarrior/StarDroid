#!/usr/bin/env bash
# Linux host test. The original data stays outside the source tree.
set -euo pipefail
if [[ $# != 1 ]]; then
    echo "Usage: bash tests/run_korhal_minimap.sh /path/to/data" >&2
    exit 2
fi
data=$(realpath "$1")
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for archive in StarDat.mpq BrooDat.mpq patch_rt.mpq BroodWar.mpq; do
    path=$(find -L "$data" -maxdepth 1 -type f -iname "$archive" -print -quit)
    if [[ -z $path ]]; then
        echo "Missing $archive" >&2
        exit 2
    fi
    ln -s "$path" "$out/$archive"
done
python3 scripts/prepare_native.py
flags=(-std=c++17 -O0 -g0 -pthread -ffunction-sections -fdata-sections
       -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE -DOPENBW_NO_SDL_MIXER
       -Itests -Inative -Inative-engine -Inative-engine/ui -Inative-engine/web)
"${CC:-cc}" -O2 -c vendor/libsmacker/smacker.c -o "$out/smacker.o"
"${CXX:-g++}" "${flags[@]}" tests/korhal_minimap.cpp native/generated/wasm_backend.cpp \
    "$out/smacker.o" -Wl,--gc-sections -o "$out/test"
"$out/test" "$out"
"$out/test" "$out" valid-only
