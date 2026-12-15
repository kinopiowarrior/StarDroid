#!/usr/bin/env bash
# Run from any directory. The native test looks up app assets in the project root.
set -euo pipefail
if (( $# < 5 )); then
    echo "Usage: $0 core-dir StarCraft.exe replay-dir output-dir previous-source [--jobs N]" >&2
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
mkdir -p "$out/dat" "$out/results" "$out/extended"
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
    if [[ $tag == current ]]; then
        compile_one tests/compare246/field.cpp "$tag"
    else
        "$CXX" "${flags[@]}" "${inc[@]}" -DSD_PRE_246 tests/compare246/field.cpp \
            "$out/backend-$tag.o" "$out/smacker-$tag.o" -Wl,--gc-sections -o "$out/$tag"
    fi
    if [[ $tag == current ]]; then
        compile_one tests/retail244.cpp extract
        compile_one tests/compare246/match.cpp match
        compile_one tests/retail246.cpp pool
        compile_one tests/compare246/window.cpp window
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

python3 tests/compare246/series.py --out "$out/extended" --core "$core" --probe "$out/current" \
    --previous-probe "$out/previous" --pc-exe "$exe" --dat-root "$out" --replays "$replays" "$@"
python3 tests/compare246/check_sequences.py "$out/results" "$out/extended" "$out/field246.json"
cmp validation/field246.json "$out/field246.json"
export STARDROID_CHECK236="$out"
SD_TERRAIN="$out/larva.terrain" python3 tests/compare246/reuse.py "$exe" < "$out/larva.in" > "$out/pc-slots.txt"
"$out/pool" "$core" app/src/main/assets/native/weave.scx
cut -d' ' -f1,2 "$out/pc-slots.txt" | "$out/pool" "$core" app/src/main/assets/native/weave.scx table > "$out/slots.txt"
python3 tests/compare246/check_pool.py "$out/pc-slots.txt" "$out/slots.txt" "$out/pool246.json"
cmp validation/pool246.json "$out/pool246.json"
printf '25908 1458\n25923 1420\n' | "$out/window" "$core" "$replays/c5e83f90aa.rep" "$out/encounter.terrain" > "$out/encounter.in"
SD_TERRAIN="$out/encounter.terrain" python3 tests/compare246/window.py "$exe" <"$out/encounter.in" >"$out/mines246.json"
cmp validation/mines246.json "$out/mines246.json"
printf '45 2 1 90 0 960 3344 0 0 159\n' | "$out/current" "$core" "$replays/broken_tags.rep" "$out/critter.terrain" >"$out/critter.in"
"$out/match" "$core" "$replays/broken_tags.rep" "$out/polypoid" 10247 0 1646
mkfifo "$out/rank.cross"
awk '$1=="R"{rank=0;check=(($2-7)%150==0)} $1=="D" && check {if($13==1646)print $2+1,rank;rank++}' <"$out/rank.cross" >"$out/rank.rows" &
reader=$!
"$out/match" "$core" "$replays/broken_tags.rep" "$out/rank" 10247 0
wait "$reader"
rm "$out/rank.cross"
SD_TERRAIN="$out/critter.terrain" python3 tests/compare246/critter.py "$exe" "$out/polypoid.cross" "$out/rank.rows" <"$out/critter.in" >"$out/polypoid246.json"
cmp validation/polypoid246.json "$out/polypoid246.json"
