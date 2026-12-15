#!/bin/bash
set -euo pipefail
d=tests/compare228
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
ln -s "$(realpath "$1")" "$w/input"
cp tests/compare226/compile.sh "$w/"
bash "$w/compile.sh" scan "$d/scan.cpp" >/dev/null
python "$d/towers.py" "$2" <"$w/scan.out" >"$w/towers"
python "$d/board.py" "$2" <"$w/scan.out" >"$w/board"
python "$d/cloak.py" "$2"
awk 'NF!=20 || $10!=$15 || $11!=$16 {n++}END{print NR,"tower orders and warnings, differences",n+0;exit (n>0 || NR!=1604)}' "$w/towers"
awk '$1=="l"{print $2}' "$w/scan.out" >"$w/prev"
paste "$w/prev" "$w/board" | awk '$1!=$11{old++} NF!=11 || $10!=$11 {n++}END{print NR,"boarding decisions, previous",old+0,"now",n+0;exit (n>0 || NR!=9360 || old!=275)}'
