#!/usr/bin/env bash
# Java-only regression tests, including local socket connections.
set -euo pipefail
if (( $# != 2 )); then echo "Usage: $0 json-jar scratch-dir" >&2; exit 2; fi
jar=$(realpath "$1")
mkdir -p "$2"
dir=$(realpath "$2")
cd "$(dirname "$0")/../.."
javac -encoding UTF-8 --release 8 -proc:none -nowarn -classpath "$jar" -sourcepath app/src/main/java -d "$dir" \
    tests/{RoomMatchTest,NearbyProtocolTest,LocalTransportTest,RoomSocketTest}.java
for name in RoomMatchTest NearbyProtocolTest LocalTransportTest RoomSocketTest; do
    java -cp "$dir:$jar" "org.openbw.androidtest.$name"
done
