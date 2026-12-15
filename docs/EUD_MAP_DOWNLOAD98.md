# Separate EUD test-map download

`StarDroid-EUD-test-maps98.zip` contains the 19 unchanged originals in
`tests/eud_maps98_sources.json`. It is a separate download; the APK and source
distribution do not contain these map archives.

The pack uses readable English filenames under `Maps/`. The original map bytes,
internal title, authored language, credits, sounds and compiled triggers remain
unchanged. `README.txt` explains the tested modes and results. `SOURCES.json`
retains source links, original filenames and authored credits;
`SHA256SUMS.txt` identifies every exact map file. Final packages also include the
complete test98 corpus report as `TEST-RESULTS.json`.

The final pack also retains the exact Zombie P1-only solo diagnosis. Its
multiplayer movement/save/replay checks and seven human viewpoints passed, while
closing Player8 in the tested P1-only session removes an authored objective and
triggers defeat. The failed solo run and failed full declared profile remain
visible; no blanket ban on other solo roles is inferred.

Import the ZIP with the normal map importer, or extract and import individual
`.scx` files. The importer ignores the documents. Larva Dodge and Unknown Person
Maze retain their authored human controller in Player1 and use the civilian role
in Player2. Survive1.2 explicitly rejects single-player. These restrictions come
from the original maps.

Build the pack after the final corpus run:

```sh
python3 tests/package_eud_maps98.py \
  --maps /path/to/original-map-directory \
  --corpus-report validation/eud-corpus98.json \
  --zombie-solo-diagnosis /path/to/verified-zombie-solo-diagnosis.json \
  --output /path/to/StarDroid-EUD-test-maps98.zip
```

The script requires a complete, source-stable test98 report covering all 19
unchanged originals. Omitting `--corpus-report` produces a clearly marked
preliminary pack with test97 results; it makes no test98 gameplay claim.

`MapPack98Test.java` exercises the actual production `NativeMaps` importer:
all 19 files are staged, byte-checked, installed and then imported a second time.
It checks 38 exact-byte imports, readable labels, persistent deduplication,
completion progress and staging cleanup. These importer checks do not substitute
for native map-admission or gameplay tests. Their receipt is
`validation/eud-map-pack98.json`.
