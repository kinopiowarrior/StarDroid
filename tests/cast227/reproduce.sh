#!/bin/bash
# Use an unpacked, prepared source tree with the Android NDK, Linux C++ headers and Python Unicorn.
set -euo pipefail
d=tests/cast227
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
# Input is a directory containing StarDat.mpq, BrooDat.mpq and patch_rt.mpq.
ln -s "$(realpath "$1")" "$w/input"
cp tests/compare226/compile.sh "$w/"
bash "$w/compile.sh" validation "$d/spells.cpp" >/dev/null
python "$d/spells.py" "$2" <"$w/validation.out" >"$w/validation.txt"
awk 'NF!=12 || $11!=$12 {failed++} END {print NR,"validity comparisons, differences",failed+0;exit (NR!=116768 || failed>0)}' "$w/validation.txt"
bash "$w/compile.sh" late tests/retail227.cpp
python "$d/late_pc.py" "$2" <"$w/validation.out" >"$w/late.txt"
python "$d/check_late.py" "$w/late.txt" "$w/late.out"
