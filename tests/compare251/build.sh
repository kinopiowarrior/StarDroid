#!/usr/bin/env bash
# Run scripts/prepare_native.py first. Keep the generated probes outside the app.
set -euo pipefail
if (( $# != 3 )); then echo "Usage: $0 data-dir output-dir prepared-250-source" >&2; exit 2; fi
core=$(realpath "$1")
prior=$(realpath "$3")
mkdir -p "$2/dat"
out=$(realpath "$2")
cd "$(dirname "$0")/../.."
cxx=${CXX:-g++}
flags=(-std=c++17 -O0 -g0 -w -pthread -ffunction-sections -fdata-sections -fno-strict-aliasing
       -D_GLIBCXX_ASSERTIONS -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE -DOPENBW_NO_SDL_MIXER
       -Itests -Itests/compare236 -Itests/compare246 -Itests/compare249 -Inative -Inative-engine -Inative-engine/ui -Inative-engine/web)
python3 tests/compare247/driver.py "$out/match.cpp"

"${CC:-gcc}" -O2 -c vendor/libsmacker/smacker.c -o "$out/smacker.o"
"$cxx" "${flags[@]}" -c native/generated/wasm_backend.cpp -o "$out/backend.o"
compile() {
    "$cxx" "${flags[@]}" "${@:3}" "$1" "$out/backend.o" "$out/smacker.o" -Wl,--gc-sections -lz -o "$out/$2"
}
compile tests/compare251/field.cpp field
compile tests/compare251/flight.cpp flight
compile tests/compare251/web.cpp web
compile tests/compare251/area.cpp area
python3 - "$out" <<'PY2'
from pathlib import Path
import sys
p=Path(sys.argv[1])
source=(p/'match.cpp').read_text()
marker='cross<<"R "<<s.current_frame;'
assert source.count(marker)==1
extra=Path('tests/compare251/detail.inc').read_text()
(p/'events.cpp').write_text(source.replace(marker,extra+'\n'+marker))
PY2
compile "$out/events.cpp" event
compile tests/retail244.cpp extract
"$out/extract" "$core" "$out/dat" </dev/null >/dev/null
"$cxx" -std=c++17 -O0 -w -Inative-engine tests/compare244/overlays.cpp -o "$out/overlays"
"$out/overlays" "$core/patch_rt.mpq" "$core/BrooDat.mpq" "$core/StarDat.mpq" >"$out/dat/damage.tsv"
compile "$out/match.cpp" match -O2
compile tests/retail249.cpp checks249
"$cxx" -std=c++17 -O0 -w -Inative-engine tests/compare248/geometry.cpp -o "$out/geometry"
"$out/geometry" "$core/patch_rt.mpq" "$core/BrooDat.mpq" "$core/StarDat.mpq" >"$out/geometry.tsv"
compile tests/retail250.cpp checks250
compile tests/step250.cpp step250
compile tests/retail251.cpp checks251
cp tests/retail251.cpp "$out/legacy.cpp"
# Use the actual previous codec, never a new file with a changed version tag.
(cd "$prior" && compile "$out/legacy.cpp" legacy -DSD_PRE251)
mkdir -p "$out/instrument"
for name in compare249 compare250 compare251;do
    cp -r "tests/$name" "$out/instrument/"
done
(cd "$prior" && compile "$out/instrument/compare251/flight.cpp" flight250 -DSD_PRE251)

(cd "$prior" && compile "$out/instrument/compare251/web.cpp" web250 -DSD_PRE251)
(cd "$prior" && compile "$out/instrument/compare251/area.cpp" area250 -DSD_PRE251)
(cd "$prior" && compile "$out/events.cpp" event250)
