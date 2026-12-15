#!/bin/bash
set -eu -o pipefail
w="$(cd "$(dirname "$0")" && pwd)"
exe="${1:?Supply the path to StarCraft.exe}"
mkdir -p "$w/classes" "$w/retest"
for n in targets fog feedback scenarios expanded; do
    bash "$w/compile.sh" "$n" "$w/$n.cpp"
done
python3 "$w/pc_extended.py" "$exe" < "$w/expanded.out" > "$w/retest/extended.tsv"
cat "$w/targets.out" "$w/fog.out" "$w/feedback.out" | python3 "$w/cursor.py" "$exe" | python3 "$w/format.py" "$w/fog.out" > "$w/retest/cursor.tsv"
python3 "$w/transport.py" "$exe" < "$w/targets.out" > "$w/retest/campaign-pc.txt"
python3 "$w/stats.py" "$exe" > "$w/retest/scores-pixels-pc.txt"
javac -d "$w/classes" app/src/main/java/org/openbw/androidtest/ResultTally224.java "$w/Score.java"
java -cp "$w/classes" org.openbw.androidtest.Score > "$w/retest/scores-java.txt"
grep -E '^(run |vision )' "$w/scenarios.out" > "$w/retest/campaign-native.txt"
grep -E '^(actor=|dot |blink |hidden |cargo )' "$w/feedback.out" > "$w/retest/feedback-native.txt"
grep '^f ' "$w/fog.out" > "$w/retest/fog-native.txt"
python3 "$w/check.py" "$w/retest"
