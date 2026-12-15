#!/usr/bin/env bash
# Run from any directory. The native test looks up app assets in the project root.
set -euo pipefail
if (( $# < 5 )); then
    echo "Usage: $0 core-dir StarCraft.exe replay-dir output-dir previous-source [series options]" >&2
    exit 2
fi
core=$(realpath "$1")
exe=$(realpath "$2")
replays=$(realpath "$3")
mkdir -p "$4"
out=$(realpath "$4")
previous=$(realpath "$5")
shift 5
cd "$(dirname "$0")/../.."
export PYTHONDONTWRITEBYTECODE=1
mkdir -p "$out/dat" "$out/results"
CXX=${CXX:-g++}
CC=${CC:-gcc}
flags=(-std=c++17 -g0 -O0 -w -pthread -ffunction-sections -fdata-sections -fno-strict-aliasing
       -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE -DOPENBW_NO_SDL_MIXER)
build_probes() {
    local src=$1 tag=$2
    local inc=(-I"$src/tests" -I"$src/tests/compare236" -I"$src/native" -I"$src/native-engine"
               -I"$src/native-engine/ui" -I"$src/native-engine/web")
    "$CC" -O2 -c "$src/vendor/libsmacker/smacker.c" -o "$out/smacker-$tag.o"
    "$CXX" "${flags[@]}" "${inc[@]}" -c "$src/native/generated/wasm_backend.cpp" -o "$out/backend-$tag.o"
    compile_one() {
        "$CXX" "${flags[@]}" "${inc[@]}" "$1" "$out/backend-$tag.o" "$out/smacker-$tag.o" -Wl,--gc-sections -o "$out/$2"
    }
    compile_one tests/compare245/field.cpp "$tag"
    if [[ $tag == current ]]; then
        compile_one tests/retail244.cpp extract
        compile_one tests/compare245/match.cpp match
    fi
}
build_probes "$PWD" current
build_probes "$previous" previous
"$out/extract" "$core" "$out/dat" </dev/null >/dev/null
"$CXX" -std=c++17 -O0 -w -Inative-engine tests/compare244/overlays.cpp -o "$out/overlays"
"$out/overlays" "$core/patch_rt.mpq" "$core/BrooDat.mpq" "$core/StarDat.mpq" >"$out/dat/damage.tsv"
python3 tests/compare245/series.py --out "$out/results" --core "$core" --probe "$out/current" \
    --previous-probe "$out/previous" --pc-exe "$exe" --dat-root "$out" --replays "$replays" "$@"
printf '0 1 2 35 0 600 800 420 450 42\n' | "$out/current" "$core" weave "$out/larva.terrain" > "$out/larva.in"
SD_TERRAIN="$out/larva.terrain" STARDROID_CHECK236="$out" python3 tests/compare245/morph.py "$exe" \
    < "$out/larva.in" > "$out/morph.json"
cmp validation/morph245.json "$out/morph.json"
