"""Build and verify the unsigned 1.9.18 APK."""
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

def verified_native_inputs():
    # The signed 1.9.17 release used the same simulation engine and wire protocol.
    receipt_data = (ROOT / "validation/native-1917.json").read_bytes()
    if hashlib.sha256(receipt_data).hexdigest() != "c831b342b3d25641a327f2dae08495172a0d3faded14423134c8d273385f2512":
        raise ValueError("Expected the sealed 1.9.17 native build receipt")
    prior = json.loads(receipt_data)
    paths = [p for group in ("native", "native-engine", "third_party", "vendor", "patches")
             for p in (ROOT / group).rglob("*") if p.is_file()]
    paths.extend(ROOT / "scripts" / name for name in
                 ("build_native_engine.py", "build_unrar.py", "build_vpx.py", "prepare_native.py"))
    inputs = {p.relative_to(ROOT).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}
    digest = hashlib.sha256(json.dumps(inputs, sort_keys=True).encode("utf-8")).hexdigest()
    if len(inputs) != prior["inputFiles"] or digest != prior["inputInventorySha256"]:
        raise ValueError("Native sources differ from the sealed 1.9.17 input inventory")
    for abi, libraries in prior["libraries"].items():
        for name, expected in libraries.items():
            if hashlib.sha256((ROOT / "native-libs" / abi / name).read_bytes()).hexdigest() != expected:
                raise ValueError(f"Bundled library differs from 1.9.17: {abi}/{name}")
    return {"base": "1.9.17", "inputFiles": len(inputs), "inputInventorySha256": digest,
            "libraries": prior["libraries"]}

def main():
    run("prepare_native.py")
    verify_package()

def verify_package():
    native = verified_native_inputs()
    check_tree_notices(ROOT)
    run("package_android_offline.py", "--tools", ROOT / ".tools",
        "--java-home", ROOT / ".tools/jdk-17.0.21+9")
    folder = ROOT / "build-native/offline-apk"
    built = json.loads((folder / "package-report.json").read_text())
    if not built["passed"] or (built["versionName"], built["versionCode"]) != ("1.9.18", 199):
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
    result = {"passed": True, "version": "1.9.18", "build": 199,
              "unsignedApkSha256": hashlib.sha256(apk.read_bytes()).hexdigest(),
              "unsignedPayload": payload, "nativeBaseline": native}
    (ROOT / "validation/normal1918-android-package.json").write_text(json.dumps(result, indent=2) + "\n")

if __name__ == "__main__":
    main()
