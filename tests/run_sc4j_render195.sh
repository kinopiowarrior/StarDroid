#!/usr/bin/env bash
# Requires the prepared native engine and a directory with the three Classic MPQs.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
core=$(realpath "${1:?Pass the Classic data directory}")
cd "$root"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
if [[ -n ${CXX:-} ]]; then
  compiler=("$CXX")
else
  compiler=(.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++
    --target=x86_64-unknown-linux-gnu --gcc-toolchain=/usr)
fi
cc -O2 -c vendor/libsmacker/smacker.c -o "$out/smacker.o"
"${compiler[@]}" -std=c++17 -O0 -g0 -w -pthread -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE \
  -DOPENBW_NO_SDL_MIXER -Itests -Inative -Inative-engine -Inative-engine/ui -Inative-engine/web \
  tests/native_sc4j_render195.cpp native/generated/wasm_backend.cpp "$out/smacker.o" -o "$out/render"
"$out/render" "$core" "$out/fixtures"
"${compiler[@]}" -std=c++17 -O0 -w -pthread tests/remastered_pack_validate128.cpp -o "$out/validate"
classes="$out/classes"
mkdir "$classes"
src=app/src/main/java/org/openbw/androidtest
jar=build-native/test-deps/json.jar
jdk=.tools/jdk-17.0.21+9/bin
cat > "$out/BuildConfig.java" <<'JAVA'
package org.openbw.androidtest;
final class BuildConfig {
    static final int VERSION_CODE = 195;
    static final String VERSION_NAME = "1.9.14";
}
JAVA
"$jdk/javac" --release 8 -encoding UTF-8 -cp "$jar:.tools/android-35/android.jar" -d "$classes" \
  "$src"/*.java "$out/BuildConfig.java" tests/{CarbotImport141Test,CarbotPartial195Test}.java
"$jdk/java" -ea -cp "$classes:$jar" org.openbw.androidtest.CarbotPartial195Test \
  "$out/skin" "$out/fixtures" "$out/validate"
