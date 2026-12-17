# StarDroid Universal 10K RC1

## Base release

StarDroid 1.9.40 (build 221)
Base commit: a45297aa3c5fcf538438e75ba8c132b1398e58a6

## Features

- Global capacity of 10,000 units in non-EUD matches.
- Selectable supply limit of 200 or 400.
- Default supply limit remains 200.
- Expanded sprite, image and order capacities.
- Extended unit identifiers.
- Multiplayer protocol 10222.
- ARM64 and x86_64 support.

## Patch application

Start with the official StarDroid-1.9.40-source.zip.

1. Extract the official source archive.
2. Copy native-universal-10k222.patch into its patches directory.
3. Apply stardroid-universal-10k-app222.patch from the extracted source root using GNU patch -p1.
4. Run python scripts/prepare_native.py.
5. Rebuild native libraries for both supported Android ABIs.
6. Package and sign using the maintainer's build workflow.

Do not apply the application patch directly to the
older baseline source tree in the Git repository.

## Validation

- 10,000-unit allocation test: PASS.
- 1,179,648 unit ID generation cases: PASS.
- 180 multiplayer packet validation cases: PASS.
- ARM64 compilation: PASS.
- x86_64 compilation: PASS.
- Source reconstruction: 781 files, zero differences.
- APK signature and alignment verification: PASS.

## Known limitations

- Full gameplay has not been tested.
- Live multiplayer synchronization has not been tested.
- Save/load and replay remain disabled.
- Stock PC LAN interoperability is unsupported.
- Android lint has not been run.
- Version, protocol and save schema changes require maintainer review.

This is an experimental contribution for upstream review,
not an official StarDroid release.
