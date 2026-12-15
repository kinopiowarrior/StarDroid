#!/bin/bash
# Usage: bash tests/compare256/run.sh DATA NEW_WORK_DIRECTORY
set -euo pipefail
suite=$(cd "$(dirname "$0")" && pwd)
old="$suite/../compare254"
prev="$suite/../compare255"
root=$(realpath "$suite/../..")
data=$(realpath "$1")
mkdir "$2"
work=$(realpath "$2")
export JOBS=${JOBS:-4}
export PYTHONDONTWRITEBYTECODE=1
cd "$root"
python3 scripts/prepare_native.py > "$work/prepare.log"
mkdir "$work/dat"
flags=(-std=c++17 -g0 -w -pthread -ffunction-sections -fdata-sections -fno-strict-aliasing
  -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE -DOPENBW_NO_SDL_MIXER
  -I"$root/tests" -I"$root/tests/compare236" -I"$root/tests/compare246" -I"$root/tests/compare249"
  -Inative -Inative-engine -Inative-engine/ui -Inative-engine/web)
gcc -O2 -c vendor/libsmacker/smacker.c -o "$work/smacker.o"
g++ "${flags[@]}" -O0 -c native/generated/wasm_backend.cpp -o "$work/backend.o"
function build_test_program {
    (cd "$1"; g++ "${flags[@]}" "$4" "$2" "$work/backend.o" "$work/smacker.o" -Wl,--gc-sections -lz -o "$work/$3")
}
build_test_program "$root" tests/retail244.cpp extract -O0
"$work/extract" "$data" "$work/dat"
g++ -std=c++17 "$suite/heap.cpp" -o "$work/heap"
python3 "$suite/pc_workers.py" "$data/StarCraft.exe" "$work"
python3 "$suite/pc_scouts.py" "$data/StarCraft.exe" "$work"
python3 "$suite/pc_queue.py" "$data/StarCraft.exe" "$work" "$work/heap"
python3 "$suite/observe.py" "$root" "$work/observed"
cp "$old"/{objective,openings}.cpp "$work/observed/tests/"
cp tests/compare253/control.cpp "$work/observed/tests/"
build_test_program "$work/observed" tests/play.cpp play -O1
build_test_program "$work/observed" tests/recheck.cpp trace -O1
build_test_program "$work/observed" tests/objective.cpp objective -O0
build_test_program "$work/observed" tests/control.cpp controls -O1
"$work/objective" "$data" 0
"$work/objective" "$data" 1
"$work/controls" "$data" "$root/app/src/main/assets/game/maps/Weave_v1.scx" "$work/control.csv"
cmp "$old/control253.csv" "$work/control.csv"
python3 "$suite/positions.py" "$work/trace" "$data" "$work/paths"
python3 "$prev/measure.py" "$work/trace" "$data" "$work/pairs"
python3 "$suite/recordings.py" "$work/trace" "$data" "$work/captures"
build_test_program "$work/observed" tests/openings.cpp openings -O1
python3 "$old/openings.py" "$work/openings" "$data" "$work/scans" "$work/openings.csv"
python3 "$suite/continuations.py" "$work/trace" "$data" "$work/continuations.csv"
python3 "$old/run.py" "$root" "$work/play" "$data" "$work/scenarios" \
  0/0/all/60000 1/0/all/24000 \
  4/0/flagged/120000 2/0/all/24000 3/0/all/24000
python3 "$old/routes_batch.py" "$root" "$data" "$work" "$work/scenarios"
python3 "$old/tally.py" "$root" "$work/scenarios" "$work/results"
python3 "$prev/near_wave.py" "$work/scenarios" "$work/chosen"
python3 "$old/rechecks.py" "$root" "$work/trace" "$data" "$work/chosen" "$work/rechecked"
python3 "$prev/replay_checks.py" "$work/trace" "$data" "$work/detail"

if [[ -n "${PRIOR_SCENARIOS:-}" ]]; then
    cp "$suite/legacy.cpp" "$work/observed/tests/"
    build_test_program "$work/observed" tests/legacy.cpp legacy -O1
    python3 "$suite/legacy.py" "$work/legacy" "$data" "$PRIOR_SCENARIOS" "$work/legacy.csv"
fi
