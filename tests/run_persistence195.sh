#!/usr/bin/env bash
# Run from the prepared source root. For migration coverage, append a schema-28 Weave save and optionally schema-29, schema-30, and schema-31 Weave saves, in order.
set -euo pipefail
core=$(realpath "${1:?Pass directory of original core MPQs}")
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
python3 tests/create_gameplay113.py --output-dir "$out" > /dev/null
python3 tests/create_eud_recovery109.py --output-dir "$out" > /dev/null
cc -O0 -c vendor/libsmacker/smacker.c -o "$out/smacker.o"
"${CXX:-c++}" -std=c++17 -O0 -g0 -pthread -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE \
    -DOPENBW_NO_SDL_MIXER -I. -Itests -Inative-engine -Inative-engine/ui -Inative-engine/web \
    tests/native_persistence195.cpp native/generated/wasm_backend.cpp "$out/smacker.o" -o "$out/test"
"$out/test" "$core" app/src/main/assets/native/weave.scx "$out/gameplay113-stopped.scx" \
    "$out/eud-recovery109-control.scx" "${@:2}"
