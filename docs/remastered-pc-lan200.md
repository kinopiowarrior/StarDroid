# Joining a StarCraft: Remastered PC on LAN

On Windows, start the Battle.net-installed game and create a LAN game using Top vs Bottom, one top slot, Fastest speed and 24 turns per second. Use a two-player map, enable map sharing and pick a fixed race for the host. On Android, import the same original SCM or SCX in Host Game. Open the nearby game list, select the PC room and join once StarDroid confirms the installed map. Bottleneck is the map covered by the Windows reference capture. Start the match on Windows once both players are ready. The Android guest takes player two. StarDroid requests Terran if its slot is initially Random.

Android checks the advertised map size, MD5 and wire checksum against the installed archive. The live lobby independently confirms the size and checksum before reporting 100% download. The checksum is the one's complement of the standard CRC32 of the whole archive. Both sides exchange ordered commands over the direct IPv4 provider, and both players' turns must be present before the game advances. Leaving sends a normal provider leave.

## Reproduce the transport check

Use the SC4J-SCR sources at commit `e7bbdc79f995dbec0dd1da5e634983cca6f2b830` and a locally installed copy of the original 68,376-byte Bottleneck map. Run from the StarDroid source root.

```sh
python tests/run_scr_lan_session200.py \
  --references /path/to/sc4j-scr \
  --java-home /path/to/jdk17 \
  --installed-map '/path/to/(2)Bottleneck.scm'
```

The test plays the Windows host side of its 21.6-second capture over local UDP to the production StarDroid client. It checks entry, the supplied player name, matching-map status, the starting seed and races, the initial frame and 34 complete game turns. Its Java transport listener supplies the recorded guest turns. The host stops at the final incomplete pair. [Windows capture and independent source](https://github.com/fogofwarlabs/sc4j-scr/tree/e7bbdc79f995dbec0dd1da5e634983cca6f2b830/scr-net/src/test)

## Android instrumentation

This optional test uses the installed app's actual native simulator and Android's active network. Supply the three core MPQs in the test app's imported `files/mpq` directory and the original Bottleneck map in `files/pc-lan-test/Bottleneck.scm`. Build the opt-in instrumentation using the app's current classes and the same local test certificate used for that validation APK.

```sh
python tests/build_instrumentation.py --only pc-lan \
  --java-home /path/to/jdk17 --app-classes /path/to/classes.jar \
  --keystore /path/to/test.p12 --key-alias test \
  --output /path/to/pc-lan-test.apk
```

On the Android emulator's host, start the captured Windows peer. The default port is 37612 on loopback.

```sh
python tests/scr_android_capture_host200.py \
  --trace /path/to/sc4j-scr/scr-net/src/test/resources/captures/lan/lan-game-start.txt
```

After `PC_CAPTURE_HOST_READY` appears, run the installed test APK through ADB. The emulator defaults to its host at `10.0.2.2`. The optional instrumentation arguments are `host`, `port`, `map` and `core`.

```sh
adb shell am instrument -w -r \
  org.openbw.androidtest.validation/org.openbw.androidtest.NativePcLan200Instrumentation
```

The host compares all 34 outbound guest game turns with the original Windows bytes. The app validates the scheduled callback sequence and executes both players' received inputs through JNI. A full match against a running retail Windows installation is a separate test.
