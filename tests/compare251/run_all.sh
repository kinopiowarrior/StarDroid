#!/usr/bin/env bash
# Use a fresh results directory. No external network services are required.
set -euo pipefail
if (( $# != 8 )); then
    echo "Usage: $0 data-dir pc-exe replay-dir probe-dir result-dir signed-apk sample-dir json-jar" >&2
    exit 2
fi
core=$(realpath "$1")
pc=$(realpath "$2")
reps=$(realpath "$3")
bin=$(realpath "$4")
mkdir -p "$5"
out=$(realpath "$5")
apk=$(realpath "$6")
schedules=$(realpath "$7")
jar=$(realpath "$8")
cd "$(dirname "$0")/../.."
jobs=${JOBS:-3}
dir=tests/compare251
map=app/src/main/assets/native/weave.scx
python3 "$dir/matrix.py" "$out"
python3 "$dir/samples.py" --prepare "$out"
"$bin/legacy" "$core" "$map" "$out/legacy" > "$out/respre" 2>&1
"$bin/checks251" "$core" "$map" "$out/legacy" > "$out/res251" 2>&1
"$bin/checks249" "$core" "$map" > "$out/res249" 2>&1
"$bin/checks250" "$core" "$reps/r3f5d3ad4a.rep" > "$out/res250" 2>&1
"$bin/step250" "$core" "$map" > "$out/resstep" 2>&1
bash tests/compare250/protocol.sh "$jar" "$out/java" > "$out/proto" 2>&1
compare() {
    python3 "$dir/run.py" --probe "$bin/$1" --pc-exe "$pc" --core "$core" --jobs "$jobs" \
        --dat-root "$bin" --geometry "$bin/geometry.tsv" --out "$out/$2" \
        --input "$out/$3.json" --pc "$dir/$4.py" --batch "$5" "${@:6}"
}
compare flight250 oldDemo examples samples 7
compare flight demo examples samples 7
for name in add train rallies;do
    compare flight250 "${name}250" "$name" flight 5
    compare flight "$name" "$name" flight 6
done
for name in web area cross fast;do
    probe=area
    if [[ "$name" == web ]];then probe=web;fi
    compare "${probe}250" "${name}250" "$name" "$probe" 16
    compare "$probe" "$name" "$name" "$probe" 16
done
compare flight250 mid250 mid flight 2
compare flight mid mid flight 2
compare flight boarding boarding flight 12
compare flight repeat repeat pools 10
compare flight edge edge flight 39
compare flight lifetime lifetime flight 36
compare flight lanes lanes flight 20 --map "$reps/r3f5d3ad4a.rep"
compare flight base base flight 39
compare flight capacity capacity pools 25
python3 "$dir/repeat_primary.py" "$out"
compare flight250 pc250regular regular flight 11
compare flight250 pc250classic classic pools 11
python3 "$dir/collect.py" --fade-inputs "$out"
compare flight fade fade fade 38
python3 "$dir/guards.py" "$core" "$pc" "$bin" "$bin/flight" "$out"
python3 "$dir/events.py" "$core" "$pc" "$reps" "$bin" "$bin/event250" "$bin/event" "$bin/web" "$bin/area" "$out"
python3 "$dir/spell_samples.py" "$core" "$pc" "$bin" "$bin/web" "$bin/web250" "$bin/area" "$bin/area250" "$out"
JOBS="$jobs" python3 "$dir/recordings.py" "$core" "$bin/match" "$reps" "$schedules" "$out"
python3 "$dir/replays.py" --core "$core" --replays "$reps" --probe "$bin/match" --out "$out/replays" --jobs "$jobs"
python3 "$dir/collect.py" "$out" "$out"
python3 "$dir/verify.py" "$apk" "$out"
python3 "$dir/report.py" "$out" "$out/audit.html"
