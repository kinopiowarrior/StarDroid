#!/usr/bin/env bash
# Linux host only. Run with the unpacked, audited 1.9.71 root, local game data and a new work directory.
set -euo pipefail
if (( $# != 3 )); then echo "Usage: bash tests/compare253/run.sh BASE_ROOT DATA NEW_WORK_DIR"; exit 2; fi
suite=$(cd "$(dirname "$0")" && pwd)
root=$(realpath "$suite/../..")
base=$(realpath "$1")
data=$(realpath "$2")
mkdir "$3"
work=$(realpath "$3")
mkdir "$work/dat"
unset SD_CASE253 SD_TRIAL_EMPTY SD_TEST_HARD253
export JOBS=${JOBS:-3}
for tree in "$base" "$root"; do
    (cd "$tree" && python3 scripts/prepare_native.py > "$work/$(basename "$tree")-prepare.log")
done
flags=(-std=c++17 -g0 -w -pthread -ffunction-sections -fdata-sections -fno-strict-aliasing
       -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE -DOPENBW_NO_SDL_MIXER
       -Inative -Inative-engine -Inative-engine/ui -Inative-engine/web)
function make_test_program {
    local tree=$1 program=$2 src=$3 opt=$4
    (cd "$tree" && g++ "${flags[@]}" "$opt" -Itests -Itests/compare236 -Itests/compare246 -Itests/compare249 \
        "$src" "$work/backend.o" "$work/smacker.o" -Wl,--gc-sections -lz -o "$work/$program")
}
cd "$root"
gcc -O2 -c vendor/libsmacker/smacker.c -o "$work/smacker.o"
g++ "${flags[@]}" -Itests -O0 -c native/generated/wasm_backend.cpp -o "$work/backend.o"
cp "$suite"/{migrate.cpp,control.cpp,checkpoint.h} "$work"
make_test_program "$base" migrate-pre "$work/migrate.cpp" -O1
make_test_program "$base" control-pre "$work/control.cpp" -O1
make_test_program "$base" extract tests/retail244.cpp -O0
make_test_program "$base" omega-probe tests/compare252_followup/omega.cpp -O0
for version in old new; do
    tree=$base
    if [[ $version = new ]]; then tree=$root; fi
    private="$work/$version-copy"
    python3 "$suite/observer.py" "$private" "$tree"
    # The logging source includes its own private copy of the runtime.
    (cd "$private" && g++ "${flags[@]}" -O1 -I"$tree/tests" -I"$tree/tests/compare236" \
        -I"$tree/tests/compare246" -I"$tree/tests/compare249" tests/campaign_trace.cpp \
        "$work/backend.o" "$work/smacker.o" -Wl,--gc-sections -lz -o "$work/$version-trace")
done
python3 "$suite/merge.py" "$work/combined.cpp"
make_test_program "$root" checks "$work/combined.cpp" -O1
python3 tests/create_gameplay113.py --output-dir "$work/fixtures"
weave=app/src/main/assets/native/weave.scx
"$work/extract" "$data" "$work/dat"
"$work/omega-probe" "$data" "$work/omega"
"$work/migrate-pre" "$data" "$work/snapshots" capture
"$work/checks" migrate "$data" "$work/snapshots" load > "$work/load.log"
"$work/checks" manager "$data" "$work/manager.csv" > "$work/manager.log"
"$work/checks" hard "$data" "$data/BroodWar.mpq" "$weave" "$work/fixtures/gameplay113-stopped.scx" > "$work/hardcheck.log"
"$work/checks" waits "$data" "$work/waits.tsv"
"$work/checks" fronts "$data" "$work/snapshots" "$work/fronts"
pc="$data/StarCraft.exe"
python3 tests/compare252_followup/pc_ai.py "$pc" "$work/waits.tsv" "$work/paired.csv"
python3 "$suite/pc_manager.py" "$pc" "$work" "$work/omega" "$work/pc-manager.json"
python3 "$suite/pc_sweep.py" "$pc" "$work" "$work/omega" "$work/pc-sweep.json"
for input in "$work"/fronts/*.inputs; do
    python3 "$suite/pc_manager.py" "$pc" "$work" "${input%.inputs}" "${input%.inputs}.json" --routes
done
"$work/control-pre" "$data" "$weave" "$work/control-pre.csv"
"$work/checks" control "$data" "$weave" "$work/control-post.csv"
cmp "$work"/control-{pre,post}.csv
runner=tests/compare252_followup/missions.py
python3 "$runner" "$data" "$work/old-trace" "$work/before" 120000
python3 "$runner" "$data" "$work/new-trace" "$work/normal" 120000
SD_TEST_HARD253=1 python3 "$runner" "$data" "$work/new-trace" "$work/hard" 120000
python3 "$suite/record.py" "$work" "$work/summary"
