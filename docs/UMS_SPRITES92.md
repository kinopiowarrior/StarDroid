# THG2 admission ordering, build 92

The random corpus map https://scmscx.com/map/Y34x9qjc contains a single ten-byte THG2 record filled with `0xff`. Its coordinates are outside the map; its pure-sprite ID is also the existing `0xffff` no-object sentinel. The native loader already skipped both cases, but the owner check ran first and rejected byte `255` before reaching either skip.

`patches/native-ums-sprites92.patch` moves the existing out-of-map and pure-sprite `0xffff` checks before owner validation. The admitted objects still require owners 0–11. It does not map extended owners to neutral, remove meaningful sprites, or change valid placed units. This restores the existing skip behavior for records which create no object.

The upstream OpenBW implementation already explicitly skips a pure sprite with ID `0xffff`: https://github.com/OpenBW/openbw/blob/master/bwgame.h (THG2 handler). The pure-sprite flag is `0x1000`; without it THG2 creates a unit, as also described by the map editor's format reference: https://docs.scmjs.dev/chk/thg2/ .

In contrast, https://scmscx.com/map/zhDrgBd7 contains an in-map THG2 Science Facility (type 116), owner 12, flags `0x8000`. That is a disabled unit sprite, not a cosmetic pure sprite. It also has an actual valid UNIT type 218 with owner 157, and the custom name for type 116 explicitly refers to a P13 speed sprite. Its unsupported extended-player rejection remains intact.

`tests/run_ums_sprites92.py` exercises the real map loader with original fixtures: all-FF records, out-of-map units and sprites, pure-sprite `0xffff` at valid coordinates, invalid owners 12/255 on actual objects, valid unit/sprite controls, mixed records and a truncated record. It asserts exact valid Marine counts, advances frames and renders accepted cases. Five baseline controls reproduce the prior rejection. The isolated candidate passed all 11 cases with unchanged sources and input maps.

The original Y34x9qjc archive passed the run with an 1,800-frame ceiling by reaching victory at frame 95. It advanced and rendered without an AI error, but ended before the save/continuation checkpoints. The original zhDrgBd7 archive still rejected owner 12 as expected. `validation/ums-sprites92.json` binds these observations to engine and executable hashes. This does not establish a full playthrough.

```sh
python3 tests/run_ums_sprites92.py --engine-dir native-engine \
  --data /path/to/core-mpqs --corpus-dir build-native/ums92-maps \
  --baseline-exe /path/to/build91-native-integration
```
