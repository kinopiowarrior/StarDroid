# Android Internet-room device fixture

The independent host runs the production UDP directory, Internet game transport, room state machine and desktop build of the native simulation. It uses two seats and permits observers. Supply the same imported core archives on the host and Android.

From the project root, set `work` to an empty scratch directory, `core` to the directory with StarDat.mpq, BrooDat.mpq and patch_rt.mpq, and `map` to a caller-owned copy of the four-player Opposing City States '98 map. The commands use a JDK 17, C++17 compiler and the org.json jar used by the host tests.

```sh
mkdir -p "$work"
cc -O2 -c vendor/libsmacker/smacker.c -o "$work/smacker.o"
c++ -std=c++17 -O1 -g0 -pthread -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE \
  -DOPENBW_NO_SDL_MIXER -Inative -Inative-engine -Inative-engine/ui -Inative-engine/web \
  tests/internet-phone204/lobby_hash.cpp native/generated/wasm_backend.cpp \
  "$work/smacker.o" -o "$work/lobby-hash"
c++ -std=c++17 -O1 -Inative-engine tests/native_mission_extract.cpp -o "$work/extract"
"$work/extract" "$map" 'staredit\scenario.chk' "$work/host.chk"
javac --release 8 -cp build-native/json-20240303.jar -sourcepath app/src/main/java \
  -d "$work" tests/internet-phone204/*.java
java -cp "$work:build-native/json-20240303.jar" org.openbw.androidtest.AndroidDirectoryHost204 \
  "$work/lobby-hash" "$core" "$map" "$work/host.chk"
```

Run the JVM in the emulator's host network namespace. The seed listens on host loopback UDP 49387. In the emulator choose Multiplayer, Internet, Network setup. Set the seed to `10.0.2.2:49387`, save and enter Join Game. The room shows Internet204 and the map name. Join it as a player or observer. Sending a lobby chat message prints it in the fixture. Restarting the activity and rejoining should print the same Android identity after `SIGNED_INTEREST`.

To start with all human seats occupied, create `"$work/observer-only"` before launching the JVM. The host fills the second seat with a CPU. The room browser should show `1/1 · Observers only`.

With a player or observer present, request the start with `touch "$work/start-match"`. With an observer and no guest player, the host changes the free seat to a CPU and waits for the observer to verify that setup. The host logs the countdown, start and a native world hash every 32 frames. `touch "$work/pause-match"` and `touch "$work/resume-match"` drive the host pause controls.

To run a second native simulation locally instead of the emulator, restart the host in the desired seat configuration and run the following command in a second shell. Use `observer` for the full human roster or `player` for the open human seat.

```sh
java -cp "$work:build-native/json-20240303.jar" org.openbw.androidtest.NativeGuest204 \
  "$work/lobby-hash" "$core" "$map" "$work/host.chk" observer
```

The guest checks signed room discovery, typed seat availability and assigned role. It transfers the map, chats, starts the host and plays 64 frames while the room protocol validates the shared simulation.
