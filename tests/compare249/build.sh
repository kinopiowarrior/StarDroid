#!/usr/bin/env bash
# Run scripts/prepare_native.py first. Keep the generated probes outside the app.
set -euo pipefail
if (( $# != 2 )); then echo "Usage: $0 data-dir output-dir" >&2; exit 2; fi
core=$(realpath "$1")
mkdir -p "$2/dat"
out=$(realpath "$2")
cd "$(dirname "$0")/../.."
cxx=${CXX:-g++}
flags=(-std=c++17 -O0 -g0 -w -pthread -ffunction-sections -fdata-sections -fno-strict-aliasing
       -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE -DOPENBW_NO_SDL_MIXER
       -Itests -Itests/compare236 -Itests/compare246 -Inative -Inative-engine -Inative-engine/ui -Inative-engine/web)
python3 tests/compare247/driver.py "$out/match.cpp"

"${CC:-gcc}" -O2 -c vendor/libsmacker/smacker.c -o "$out/smacker.o"
"$cxx" "${flags[@]}" -c native/generated/wasm_backend.cpp -o "$out/backend.o"
compile() {
    "$cxx" "${flags[@]}" "$1" "$out/backend.o" "$out/smacker.o" -Wl,--gc-sections -lz -o "$out/$2"
}
compile tests/compare249/field.cpp field
compile tests/retail244.cpp extract
"$out/extract" "$core" "$out/dat" </dev/null >/dev/null
"$cxx" -std=c++17 -O0 -w -Inative-engine tests/compare244/overlays.cpp -o "$out/overlays"
"$out/overlays" "$core/patch_rt.mpq" "$core/BrooDat.mpq" "$core/StarDat.mpq" >"$out/dat/damage.tsv"
compile "$out/match.cpp" match
compile tests/retail249.cpp checks
"$cxx" -std=c++17 -O0 -w -Inative-engine tests/compare248/geometry.cpp -o "$out/geometry"
"$out/geometry" "$core/patch_rt.mpq" "$core/BrooDat.mpq" "$core/StarDat.mpq" >"$out/geometry.tsv"
compile tests/compare249/draw.cpp draw
