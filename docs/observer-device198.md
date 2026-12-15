# Android replay observer test

Use a test device with StarDroid and the original core game files already imported. Import `tests/fixtures/ums-same-force-build195.rep` through the app's Replay screen. The included test drives the normal replay opener and Android MotionEvent path. It opens and closes the Statistics dialog by touch and mouse, switches the selected player, and checks replay APM access. It checks that the former Players and Production button positions pass through to the map. Four interleaved CPU-render passes compare 30 and 15 presents across the same 120 simulation frames. Loading is outside the timing window.

After building the app, use its compiled `build-native/offline-apk/classes.jar` and the SDK and JDK used for that build. Create and sign the focused test APK using the same local test certificate as the app. Android requires a matching certificate for instrumentation. The signing command can prompt for the local keystore password.

```sh
python3 tests/build_replay_instrumentation198.py --java-home "$JAVA_HOME" --output /tmp/observer198-unsigned.apk
java -jar .tools/android-15/lib/apksigner.jar sign --ks "$TEST_KEYSTORE" --out /tmp/observer198-tests.apk /tmp/observer198-unsigned.apk
adb install -r /tmp/observer198-tests.apk
adb shell am instrument -w -e replayName ums-same-force-build195 org.openbw.androidtest.validation/org.openbw.androidtest.NativeReplayObserver198Instrumentation
adb pull /sdcard/Android/data/org.openbw.androidtest/files/native-replay198 ./observer-device-results
```

The aggregate tester uses the same suite. Build all 14 registered entries with `python3 tests/build_instrumentation.py --unsigned --output /tmp/all-native-tests.apk` and sign using the app’s local test certificate. Both the aggregate and focused builds passed Java compilation, DEX conversion and manifest packaging.

The instrumentation writes a JSON report with app and test APK identities, Android version, ABI, timing measurements and a screenshot of the Statistics dialog. A device run requires a connected, authorized Android target. The release validation compiled and packaged the test. Its published timings came from the host CPU renderer.
