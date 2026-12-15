#!/bin/bash
set -eu
src=$(find "$1/src" -name CascStorage.java -print -quit)
test -f "$src"
mkdir -p "$2"
grep -q 'try{return archive.readFile(path);}' "$src"
sed 's/try{return archive.readFile(path);}catch(java.io.IOException ignored){}/byte[] data; try{data=archive.readFile(path);}catch(java.io.IOException missing){continue;}return TerrainInput.read(path,data);/' "$src" >"$2/CascStorage.java"
g++ -std=c++17 -O1 -Inative-engine tests/compare247/metadata.cpp -o "$2/tables"
"$2/tables" "$2/delta"
"$3/bin/javac" -J-Xmx210m -J-XX:ActiveProcessorCount=1 -cp "$1/classes:$4" -d "$2" "$2/CascStorage.java" tests/compare247/TerrainInput.java tests/compare246/ReplayCross.java
