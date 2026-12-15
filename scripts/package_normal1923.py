"""Build and verify the unsigned 1.9.23 APK."""
import hashlib
import json
import os
import re
from pathlib import Path
import subprocess
import sys
import zipfile
from distribution_notices import check_apk_notices, check_tree_notices

ROOT = Path(__file__).resolve().parents[1]
ABIS = ("arm64-v8a", "x86_64")

def run(script, *args):
    subprocess.run([sys.executable, ROOT / "scripts" / script, *args], cwd=ROOT, check=True)

def native_source_identity():
    paths = [p for group in ("native", "native-engine", "third_party", "vendor", "patches")
             for p in (ROOT / group).rglob("*") if p.is_file()]
    paths.extend(ROOT / "scripts" / name for name in
                 ("build_native_engine.py", "build_unrar.py", "build_vpx.py", "prepare_native.py"))
    inputs = {p.relative_to(ROOT).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}
    return len(inputs), hashlib.sha256(json.dumps(inputs, sort_keys=True).encode("utf-8")).hexdigest()

def native_libraries():
    names = ("libopenbw.so", "libsmacker.so", "libstardroid_archive.so")
    return {abi: {name: hashlib.sha256((ROOT / "native-libs" / abi / name).read_bytes()).hexdigest()
                  for name in names} for abi in ABIS}

def verified_native_inputs():
    receipt = json.loads((ROOT / "validation/native-1923.json").read_text())
    count, digest = native_source_identity()
    if (not receipt["passed"] or receipt["version"] != "1.9.23" or receipt["build"] != 204
            or receipt["inputFiles"] != count or receipt["inputInventorySha256"] != digest
            or receipt["libraries"] != native_libraries() or receipt["changedInputs"]):
        raise ValueError("Native build receipt, compiled ABIs and current inputs differ")
    return receipt

def main():
    run("prepare_native.py")
    count, digest = native_source_identity()
    for abi in ABIS:
        run("build_native_engine.py", abi, "--skip-prepare")
    if (count, digest) != native_source_identity():
        raise ValueError("Native source changed during compilation")
    receipt = {"passed": True, "version": "1.9.23", "build": 204, "abis": list(ABIS),
               "inputFiles": count, "inputInventorySha256": digest, "changedInputs": [],
               "libraries": native_libraries()}
    (ROOT / "validation/native-1923.json").write_text(json.dumps(receipt, indent=2) + "\n")
    verify_package()

def verify_package():
    native = verified_native_inputs()
    java_home = Path(os.environ.get("STARDROID_JAVA_HOME", ROOT / ".tools/jdk-17.0.21+9"))
    check_tree_notices(ROOT)
    run("package_android_offline.py", "--tools", ROOT / ".tools",
        "--java-home", java_home)
    folder = ROOT / "build-native/offline-apk"
    built = json.loads((folder / "package-report.json").read_text())
    if not built["passed"] or (built["versionName"], built["versionCode"]) != ("1.9.23", 204):
        raise ValueError("Unexpected Android build identity")
    apk = folder / "aligned-unsigned.apk"
    with zipfile.ZipFile(apk) as archive:
        check_apk_notices(archive)
        if archive.testzip() or len(archive.namelist()) != len(set(archive.namelist())):
            raise ValueError("Invalid APK ZIP")
        payload = {entry.filename: {"bytes": entry.file_size,
                   "sha256": hashlib.sha256(archive.read(entry)).hexdigest()}
                   for entry in archive.infolist()}
        for abi in ABIS:
            for name in ("libopenbw.so", "libsmacker.so", "libstardroid_archive.so"):
                library = ROOT / "native-libs" / abi / name
                if payload[f"lib/{abi}/{name}"]["sha256"] != hashlib.sha256(library.read_bytes()).hexdigest():
                    raise ValueError(f"APK contains unexpected {abi}/{name}")
    provider_files = (ROOT / "app/src/main/java/org/openbw/androidtest/scrprovider").glob("*.java")
    expected = {"org/openbw/androidtest/scrprovider/" + path.stem for path in provider_files}
    expected.update("org/openbw/androidtest/" + name for name in
                    ("RemasteredLanBrowser200", "RemasteredMdns200", "ScrLanPeer200", "ScrLanClient200", "ScrMapTransfer201",
                     "InternetRoom204", "InternetReliable204", "InternetIdentity204", "InternetNetwork204",
                     "InternetNearby204", "InternetRoutes204", "Directory204", "GameRelay204",
                     "RoomMatch", "RoomMatch$Peer", "NativeSurface"))
    dexdump = ROOT / ".tools/android-15/dexdump"
    dex_classes = subprocess.check_output([dexdump, apk], text=True, errors="replace")
    defined = set(re.findall(r"Class descriptor\s*:\s*'L([^;]+);'", dex_classes))
    owner = "org/openbw/androidtest/RoomMatch"
    # dexdump groups the method definitions with their declaring class.
    block = next((s for s in re.split(r"(?m)^Class #\d+\s*-", dex_classes)
                  if re.search(r"Class descriptor\s*:\s*'L"+re.escape(owner)+r";'", s)), "")
    observer_methods = ("allowObservers204", "observing204", "requestObserver204")
    for name in observer_methods:
        if not re.search(r"name\s*:\s*'"+name+"'", block):
            raise ValueError("Missing observer method in packaged RoomMatch: "+name)
    title_music = "org/openbw/androidtest/LaunchMusic201"
    if title_music not in defined:
        raise ValueError("Missing startup music component in APK")
    if expected - defined:
        raise ValueError(f"Missing production network classes in APK: {sorted(expected - defined)}")
    result = {"passed": True, "version": "1.9.23", "build": 204,
              "unsignedApkSha256": hashlib.sha256(apk.read_bytes()).hexdigest(),
              "unsignedPayload": payload, "nativeBuild": native, "observerDexMethods": list(observer_methods), "networkDexClasses": sorted(expected), "titleMusicDex": title_music,
              "javaCompiler": subprocess.check_output([str(java_home / "bin/javac"), "-version"], text=True).strip()}
    (ROOT / "validation/normal1923-android-package.json").write_text(json.dumps(result, indent=2) + "\n")

if __name__ == "__main__":
    main()
