#!/usr/bin/env bash
# Uses the compiled probes and inputs documented in README.md.
set -euo pipefail
if (( $# != 6 )); then
    echo "Usage: $0 data-dir pc-exe replay-dir probe-dir result-dir signed-apk" >&2
    exit 2
fi
core=$(realpath "$1")
pc=$(realpath "$2")
replays=$(realpath "$3")
bin=$(realpath "$4")
mkdir -p "$5"
out=$(realpath "$5")
apk=$(realpath "$6")
cd "$(dirname "$0")/../.."
jobs=${JOBS:-3}
dir=tests/compare250
for src in matrix spells groups effects lanes; do
    python3 "$dir/$src.py" "$out/$src.json"
done
python3 "$dir/edges.py" "$out/test1.json"
python3 - "$out" <<'PY'
import json,sys
from pathlib import Path
d=Path(sys.argv[1])
old=json.loads(Path('validation/layers249.json').read_bytes())['cases']
new=json.loads((d/'matrix.json').read_bytes())['cases']
(d/'all.json').write_text(json.dumps({'cases':old+new}))
PY
"$bin/checks249" "$core" app/src/main/assets/native/weave.scx > "$out/reg249" 2>&1
"$bin/checks250" "$core" "$replays/r3f5d3ad4a.rep" > "$out/reg250" 2>&1
"$bin/step250" "$core" app/src/main/assets/native/weave.scx > "$out/step250" 2>&1
compare_field() {
    python3 "$dir/run.py" --probe "$bin/field" --pc-exe "$pc" --core "$core" --jobs "$jobs" \
        --dat-root "$bin" --geometry "$bin/geometry.tsv" --out "$out/$1" "${@:2}"
}
compare_field control5 --tank --warm 0 1 4 16 64 --batch 30
compare_field track5 --track --warm 0 4
for frame in 2 5 9; do compare_field "after$frame" --tank --order-tick "$frame" --warm 0 4 --batch 30; done
compare_field deep5 --input "$out/all.json" --batch 64
python3 - "$out" <<'PY'
import json,sys
from pathlib import Path
sys.path.insert(0,'tests/compare250')
from collect import read
out=Path(sys.argv[1])
records=read(out/'deep5')
selected=[q for q in records.values()if q['audit']['role']>q['layers']['detached']]
(out/'inspect_roles.json').write_text(json.dumps(dict(cases=selected)))
PY
compare_field role5 --input "$out/inspect_roles.json" --pc "$dir/roles.py"
compare_field effects5 --input "$out/effects.json" --batch 38
compare_field spells5 --input "$out/spells.json" --batch 8
compare_field lanes5 --input "$out/lanes.json" --map "$replays/r3f5d3ad4a.rep" --batch 24
compare_field groups5 --input "$out/groups.json" --batch 18
compare_field edges5 --input "$out/test1.json" --batch 16
compare_field queue5 --input "$out/test1.json" --suite hangar --logical-queue --batch 10
python3 "$dir/replays.py" --probe "$bin/match" --core "$core" --replays "$replays" --jobs "$jobs" --out "$out/sc4j5"
python3 "$dir/collect.py" "$out" "$out/measurements"
python3 "$dir/verify.py" "$apk" "$out/measurements"
python3 "$dir/report.py" "$out/measurements" "$out/StarDroid-1.9.69-audit.html"
