"""Build and exercise the native MPQ, locale and mixer paths using caller-owned data."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import wave


def make_tone(path, period):
    with wave.open(str(path), "wb") as out:
        out.setparams((1, 2, 8000, 0, "NONE", "not compressed"))
        out.writeframes(b"".join(struct.pack("<h", 8500 if (i // period) % 2 else -8500)
                                 for i in range(8000)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--engine", type=Path, help="Prepared engine matching the source release")
    parser.add_argument("--core", type=Path, required=True, help="Directory containing the three game MPQs")
    parser.add_argument("--legacy", action="store_true", help="Run against the original 3-argument locale API")
    args = parser.parse_args()
    root = args.root.resolve()
    engine = (args.engine or root / "native-engine").resolve()
    include_paths = [engine, engine / "ui", engine / "web", root / "tests"]
    cxx = os.environ.get("CXX", "g++")
    options = ["-std=c++17", "-O0", "-g0", "-ffunction-sections", "-fdata-sections",
               "-pthread", "-DOPENBW_ENABLE_UI", "-DOPENBW_NO_SDL_IMAGE", "-DOPENBW_NO_SDL_MIXER"]
    options += ["-I" + str(p) for p in include_paths]
    if args.legacy:
        options.append("-DSTARDROID_TEST_LEGACY_UNIT_ORDER")
    sys.path.insert(0, str(root / "tests"))
    from create_content_import128 import mpq
    from create_ums_fixtures89 import chunk, scenario, unit
    with tempfile.TemporaryDirectory() as td:
        work = Path(td)
        english, german = work / "english.wav", work / "german.wav"
        make_tone(english, 19)
        make_tone(german, 13)
        raw = scenario("settings")
        chunks, pos = {}, 0
        while pos < len(raw):
            name, size = struct.unpack_from("<4sI", raw, pos)
            chunks[name], pos = raw[pos + 8:pos + 8 + size], pos + 8 + size
        chunks[b"OWNR"] = bytes([6, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7])
        chunks[b"UNIT"] = unit(0, 0, 700, 700, 1)
        chunks[b"TRIG"] = b""
        game_map = work / "voices.scx"
        game_map.write_bytes(mpq({
            "staredit/scenario.chk": b"".join(chunk(key.decode(), content) for key, content in chunks.items()),
            "sound/terran/marine/tmapss00.wav": english.read_bytes(),
        }))
        smacker = work / "smacker.o"
        subprocess.run([os.environ.get("CC", "gcc"), "-O2", "-c", root / "vendor/libsmacker/smacker.c",
                        "-o", smacker], check=True)
        backend = root / "native/generated/wasm_backend.cpp"
        test = Path(__file__).with_name("native_unit_voice_priority218.cpp")
        binary = work / "voices"
        subprocess.run([cxx, *options, test, backend, smacker, "-Wl,--gc-sections", "-o", binary], check=True)
        data_dir = args.core / "mpq" if (args.core / "mpq").is_dir() else args.core
        local_data = {f.name.lower(): f for f in data_dir.iterdir() if f.is_file()}
        mpqs = [local_data[name] for name in ["stardat.mpq", "broodat.mpq", "patch_rt.mpq"]]
        subprocess.run([binary, *mpqs, game_map, work / "locales-root", german, english],
                       check=True, timeout=120)


if __name__ == "__main__":
    main()
