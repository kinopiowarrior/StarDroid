"""Build and verify both Android ABIs and the unsigned 1.9.16 APK."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import zipfile
from distribution_notices import check_apk_notices, check_tree_notices

ROOT = Path(__file__).resolve().parents[1]
ABIS = ("arm64-v8a", "x86_64")

def run(script, *args):
    subprocess.run([sys.executable, ROOT / "scripts" / script, *args], cwd=ROOT, check=True)

def build_abi(abi):
    run("build_native_engine.py", abi, "--skip-prepare")

def main():
    run("prepare_native.py")
    for abi in ABIS:
        build_abi(abi)
    verify_package()

def verify_package():
    check_tree_notices(ROOT)
    run("package_android_offline.py", "--tools", ROOT / ".tools",
        "--java-home", ROOT / ".tools/jdk-17.0.21+9")
    folder = ROOT / "build-native/offline-apk"
    built = json.loads((folder / "package-report.json").read_text())
    if not built["passed"] or (built["versionName"], built["versionCode"]) != ("1.9.16", 197):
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
    result = {"passed": True, "version": "1.9.16", "build": 197,
              "unsignedApkSha256": hashlib.sha256(apk.read_bytes()).hexdigest(),
              "unsignedPayload": payload}
    (ROOT / "validation/normal1916-android-package.json").write_text(json.dumps(result, indent=2) + "\n")

if __name__ == "__main__":
    main()
