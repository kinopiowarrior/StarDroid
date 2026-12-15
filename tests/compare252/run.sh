#!/usr/bin/env bash
# Prepared current and previous trees, external data and a new results path.
set -euo pipefail
if (( $# != 5 )); then
    echo "Usage: $0 data-dir PC-exe replay-dir prepared-1.9.70 new-out-dir" >&2
    exit 2
fi
data=$(realpath "$1")
pc=$(realpath "$2")
reps=$(realpath "$3")
prior=$(realpath "$4")
mkdir "$5"
out=$(realpath "$5")
cd "$(dirname "$0")/../.."
now=$PWD
test -f "$prior/native-engine/ui/ui.h"
test -f native-engine/ui/ui.h
mkdir -p "$out"/{log,include,dat,prior,final}
export EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=2
cxx=${CXX:-g++}
jobs=${JOBS:-3}
log="$out/log"
scenes="$now/tests/compare252"
map=app/src/main/assets/native/weave.scx
if [[ -d .tools/android-ndk-r27d ]]; then
    headers=$PWD/.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include
    for dir in EGL GLES2 GLES3 KHR;do ln -s "$headers/$dir" "$out/include/";done
fi
flags=(-std=c++17 -O0 -g0 -w -pthread -ffunction-sections -fdata-sections -fno-strict-aliasing
    -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE -DOPENBW_NO_SDL_MIXER
    -Itests -Itests/compare236 -Itests/compare246 -Itests/compare249 -Inative -Inative-engine -Inative-engine/ui -Inative-engine/web)
gl=(-DUSE_OZONE -I"$out/include")
egl=(-l:libGL.so.1 -l:libEGL.so.1)
"${CC:-gcc}" -O2 -c vendor/libsmacker/smacker.c -o "$out/smacker.o"
"$cxx" "${flags[@]}" -c native/generated/wasm_backend.cpp -o "$out/backend.o"
compile_native() {
    local src=$1 bin=$2
    shift 2
    "$cxx" "${flags[@]}" "$src" "$out/backend.o" "$out/smacker.o" "$@" -Wl,--gc-sections -lz -o "$out/$bin"
}
compile_native tests/retail244.cpp extract
"$out/extract" "$data" "$out/dat" </dev/null >/dev/null
for pair in 'compare244/overlays dat/damage' 'compare248/geometry geometry';do
    "$cxx" -std=c++17 -O0 -w -Inative-engine "tests/${pair% *}.cpp" -o "$out/tables"
    "$out/tables" "$data/patch_rt.mpq" "$data/BrooDat.mpq" "$data/StarDat.mpq" > "$out/${pair#* }.tsv"
done
# The original C++ main has an implicit zero return. Make it explicit
# when calling the same test as a function from scene.cpp.
sed -e 's/^int main(/int retained_classic169(/' \
    -e 's/^} catch(const std::exception/    return 0;\n} catch(const std::exception/' \
    tests/native_classic_gpu_review169.cpp > "$out/include/classic_review252.h"
sed 's%../native_gpu132.cpp%native_gpu132.cpp%' "$scenes/layers.cpp" > "$out/layers.cpp"
python3 "$scenes/cases.py" "$out/inputs.json"
for version in 251 252;do
    cd "$now"
    run=final
    tag=final
    expected=0
    if [[ $version == 251 ]];then cd "$prior"; run=prior; tag=prior; expected=2;fi
    "$cxx" -std=c++17 -O1 -pthread -Inative "$scenes/tone.cpp" -o "$out/tone"
    "$out/tone" > "$log/tone$version.pcm"
    "$cxx" -std=c++17 -O1 -pthread -Inative "$scenes/mix.cpp" -o "$out/mix"
    rc=0
    "$out/mix" > "$log/mix$version" 2>&1 || rc=$?
    test "$rc" -eq "$expected"
    "$cxx" -std=c++17 -O1 -pthread "${gl[@]}" -c native/gpu_renderer.cpp -o "$out/gpu.o"
    "$cxx" -std=c++17 -O1 -pthread -Itests "${gl[@]}" "$out/layers.cpp" "$out/gpu.o" "${egl[@]}" -o "$out/hd"
    "$out/hd" > "$log/hd$version"
    compile_native "$scenes/scene.cpp" scene -D_GLIBCXX_ASSERTIONS "${gl[@]}" "$out/gpu.o" "${egl[@]}"
    rc=0
    "$out/scene" "$data" "$map" > "$log/scene$tag" 2>&1 || rc=$?
    test "$rc" -eq "$expected"
    "$out/scene" "$data" "$map" review > "$log/review$tag" 2>&1
    compile_native "$scenes/edge.cpp" "$run/edge" -D_GLIBCXX_ASSERTIONS
    cd "$now"
    python3 tests/compare251/run.py --core "$data" --pc-exe "$pc" --probe "$out/$run/edge" \
        --dat-root "$out" --geometry "$out/geometry.tsv" --input "$out/inputs.json" \
        --pc tests/compare251/area.py --out "$out/$run/cases" --jobs "$jobs" --batch 9
done
"$cxx" -std=c++17 -O1 -pthread "${gl[@]}" tests/native_classic_gpu169.cpp "$out/gpu.o" "${egl[@]}" -o "$out/classic"
"$out/classic" > "$log/classic"
"$cxx" -std=c++17 -O1 -pthread -Inative -fsanitize=address,undefined -fno-omit-frame-pointer "$scenes/mix.cpp" -o "$out/sanmix"
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$out/sanmix" > "$log/sanmix"
"$cxx" -std=c++17 -O2 -pthread tests/native_mixer151.cpp -o "$out/voices"
"$out/voices" > "$log/check151"
python3 - "$out" <<'PY'
import sys
from pathlib import Path
sys.path.insert(0,'tests')
from retail_voices222 import make_fixture
from run_audio223 import replay_fixture
out=Path(sys.argv[1])
make_fixture(out/'units.scx')
replay_fixture(out/'speech.scx')
PY
args=("$data/StarDat.mpq" "$data/BrooDat.mpq" "$data/patch_rt.mpq" "$out/units.scx")
compile_native "$scenes/bank.cpp" bank -D_GLIBCXX_ASSERTIONS
"$out/bank" "${args[@]}" > "$log/bankfinal" 2>&1
{
    for test in scenario_mixer223 menu_mixer224;do
        "$cxx" -std=c++17 -O1 "tests/$test.cpp" -o "$out/$test"
        "$out/$test"
    done
    for test in audio_parity223 audio_parity224 replay_wav223;do
        compile_native "tests/$test.cpp" "$test"
        if [[ $test == replay* ]]; then "$out/$test" "$data" "$out/speech.scx"
        else "$out/$test" "${args[@]}"; fi
    done
} > "$log/reg" 2>&1
bash "$scenes/ogg.sh" "$out"
python3 tests/compare247/driver.py "$out/driver.cpp"
compile_native "$out/driver.cpp" match -O2
python3 tests/compare251/replays.py --core "$data" --replays "$reps" --probe "$out/match" --out "$out/replays" --jobs "$jobs"
python3 "$scenes/record.py" "$out" "$out/validation"
