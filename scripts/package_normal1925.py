#!/usr/bin/env python3
"""Build the Java-only 1.9.25 update against the verified 1.9.24 native libraries."""
import hashlib
import json
import os
import re
import subprocess
import zipfile
from pathlib import Path

from distribution_notices import check_apk_notices, check_tree_notices
from package_normal1923 import ROOT, run, verified_native_inputs


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def package():
    run("prepare_native.py")
    native = verified_native_inputs()
    check_tree_notices(ROOT)
    tools = Path(os.environ.get("STARDROID_ANDROID_TOOLS", ROOT / ".tools"))
    java = Path(os.environ.get("STARDROID_JAVA_HOME", tools / "jdk-17.0.21+9"))
    java_sources = {p.relative_to(ROOT).as_posix(): sha(p)
                    for p in (ROOT / "app/src/main/java").rglob("*.java")}
    run("package_android_offline.py", "--tools", tools, "--java-home", java)
    work = ROOT / "build-native/offline-apk"
    built = json.loads((work / "package-report.json").read_text())
    if java_sources != built["javaSources"]:
        raise ValueError("Android sources changed during compilation. Rebuild using the final sources.")
    if (built["applicationId"], built["versionName"], built["versionCode"]) != ("org.openbw.androidtest", "1.9.25", 206):
        raise ValueError("Compiled manifest has the wrong application ID or version")
    apk = work / "aligned-unsigned.apk"
    if not built["passed"] or built["apkSha256"] != sha(apk):
        raise ValueError("Unsigned package changed after compilation")
    with zipfile.ZipFile(apk) as archive:
        check_apk_notices(archive)
        if archive.testzip() or len(archive.namelist()) != len(set(archive.namelist())):
            raise ValueError("Invalid APK ZIP")
        payload = {e.filename: {"bytes": e.file_size, "sha256": hashlib.sha256(archive.read(e)).hexdigest()}
                   for e in archive.infolist()}
        for abi, libraries in native["libraries"].items():
            for name, digest in libraries.items():
                if payload["lib/" + abi + "/" + name]["sha256"] != digest:
                    raise ValueError("Native APK output differs from verified 1.9.24 binary")
    listing = subprocess.check_output([tools / "android-15/dexdump", apk], text=True, errors="replace")
    descriptors = set(re.findall(r"Class descriptor\s*:\s*'L([^;]+);'", listing))
    required = {"org/openbw/androidtest/" + n for n in (
        "MainActivity", "NativeSurface", "NativeGlue", "LaunchTiming205", "LaunchTitle199", "LaunchMusic201", "GameLocales149",
        "LocaleAvailability150", "GameLanguage", "LaunchTiming205$Span", "ImportedTitle200",
        "NativeData", "NativeArt", "RemasteredArt", "Hd2Movie",
        "ScrLanClient200", "RoomMatch", "InternetRoom204")}
    if required - descriptors:
        raise ValueError("Missing expected startup or multiplayer classes from DEX")
    result = {"passed": True, "version": "1.9.25", "build": 206, "unsignedApkSha256": sha(apk),
              "unsignedPayload": payload, "nativeBuild": native, "javaSources": built["javaSources"],
              "javaCompiler": subprocess.check_output([java / "bin/javac", "-version"], text=True).strip(),
              "verifiedDexClasses": sorted(required)}
    (ROOT / "validation/normal1925-android-package.json").write_text(json.dumps(result, indent=2) + "\n")


if __name__ == "__main__":
    package()
