#!/usr/bin/env python3
"""Run local fog, placement, renderer-switch and format checks.

Supply the three Classic MPQs and a directory containing EGL, GLES3 and KHR headers.
The GLES checks run with a surfaceless Mesa software renderer on Linux.
"""
import argparse
import os
import re
import shutil
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def java_cache_probe(work):
    # Build the exact production classes javac reaches from the probe. No APK,
    # generated Android resources, previously compiled app jar or Maven jar is needed.
    pinned = ROOT / ".tools/jdk-17.0.21+9/bin"
    jdk_dirs = [pinned]
    if os.environ.get("JAVA_HOME"):
        jdk_dirs.append(Path(os.environ["JAVA_HOME"]) / "bin")
    if shutil.which("javac"):
        jdk_dirs.append(Path(shutil.which("javac")).resolve().parent)
    java = next((folder for folder in jdk_dirs if all((folder / exe).is_file() for exe in ("java", "javac"))), None)
    platforms = [ROOT / ".tools/android-35/android.jar"]
    for variable in ("ANDROID_SDK_ROOT", "ANDROID_HOME"):
        if os.environ.get(variable):
            platforms.append(Path(os.environ[variable]) / "platforms/android-35/android.jar")
    android = next((path for path in platforms if path.is_file()), None)
    if java is None or android is None:
        raise RuntimeError("The UI probe needs JDK 17 and the Android 35 platform jar. "
                           "Use scripts/setup_toolchain161.py or set JAVA_HOME and ANDROID_HOME.")

    gradle = (ROOT / "app/build.gradle").read_text()
    code = re.search(r"\bversionCode\s+(\d+)", gradle).group(1)
    name = re.search(r"\bversionName\s+'([^']+)'", gradle).group(1)
    classes = work / "ui-classes"
    classes.mkdir(parents=True, exist_ok=True)
    config = work / "BuildConfig.java"
    config.write_text("package org.openbw.androidtest;\nfinal class BuildConfig {\n"
                      f"  static final int VERSION_CODE = {code};\n"
                      f'  static final String VERSION_NAME = "{name}";\n}}\n')
    subprocess.run([java / "javac", "-J-Xmx320m", "--release", "8", "-encoding", "UTF-8",
                    "-sourcepath", "app/src/main/java", "-classpath", android, "-d", classes,
                    config, "tests/ArtCache197Test.java"], cwd=ROOT, check=True)
    shim = work / "Bitmap.java"
    shim.write_bytes((ROOT / "tests/Bitmap197.java.in").read_bytes())
    subprocess.run([java / "javac", "-J-Xmx64m", "--release", "8", "-d", classes, shim], check=True)
    subprocess.run([java / "java", "-Xmx96m", "-cp", str(classes) + os.pathsep + str(android),
                    "org.openbw.androidtest.ArtCache197Test", work / "ui-fixture"], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for option in ("core", "include", "work"):
        parser.add_argument("--" + option, required=True, type=Path)
    args = parser.parse_args()
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=True)
    if os.environ.get("CXX"):
        compiler = [os.environ["CXX"]]
    else:
        clang = ROOT / ".tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"
        compiler = [clang, "--target=x86_64-unknown-linux-gnu", "--gcc-toolchain=/usr"] if clang.exists() else ["c++"]
    flags = ["-std=c++17", "-O0", "-g0", "-w", "-pthread", "-DOPENBW_ENABLE_UI", "-DOPENBW_NO_SDL_IMAGE",
             "-DOPENBW_NO_SDL_MIXER", "-Inative-engine", "-Inative-engine/ui", "-Inative-engine/web"]

    def run(argv, **kwargs):
        subprocess.run(argv, cwd=ROOT, check=True, **kwargs)
    backend, smacker = work / "backend.o", work / "smacker.o"
    run(["cc", "-O2", "-c", "vendor/libsmacker/smacker.c", "-o", smacker])
    run([*compiler, *flags, "-c", "native/generated/wasm_backend.cpp", "-o", backend])
    for name, obj in [("native_remastered_assets", []), ("native_minimap165", [backend]),
                      ("native_visibility197", [backend, smacker])]:
        exe = work / name
        run([*compiler, *flags, "tests/" + name + ".cpp", *obj, "-o", exe])
        run([exe])
    exe = work / "scene-switch"
    run([*compiler, *flags, "-DUSE_OZONE", "-D__GBM__", "-I" + str(args.include.resolve()),
         "tests/native_scene_switch197.cpp", "native/gpu_renderer.cpp", backend, smacker,
         "-l:libGL.so.1", "-l:libEGL.so.1", "-o", exe])
    run([exe, args.core.resolve(), work / "fixtures"], env=dict(os.environ, LIBGL_ALWAYS_SOFTWARE="1"))
    java_cache_probe(work)
    print("PASS rendering checks for items 44–46 and 50")


if __name__ == "__main__":
    main()
