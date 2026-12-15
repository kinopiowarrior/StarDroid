#!/usr/bin/env python3
"""Build and verify the StarDroid Android release with the pinned Android toolchain."""
import argparse
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile

from distribution_notices import check_tree_notices, check_apk_notices
from package_android_offline import NATIVE_LIBRARIES

ROOT = Path(__file__).resolve().parents[1]
ABIS = ("arm64-v8a", "x86_64")
LIBS = NATIVE_LIBRARIES
OWNER_CERT = "40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e"


def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def native_inputs():
    files = [ROOT / name for name in ("CAMPAIGN-BUILD.json", "UPSTREAM.json")]
    files.extend((ROOT / "scripts").glob("build_*_import.py"))
    for folder in ("native", "native-engine", "vendor", "third_party", "patches"):
        files.extend(p for p in (ROOT / folder).rglob("*") if p.is_file())
    for name in ("prepare_native.py", "prepare_feedback.py", "prepare_presentation.py",
                 "build_vpx.py", "build_unrar.py", "build_native_engine.py"):
        files.append(ROOT / "scripts" / name)
    return {p.relative_to(ROOT).as_posix(): digest(p) for p in sorted(files)}


def native_libraries():
    return {f"lib/{abi}/{name}": digest(ROOT / "native-libs" / abi / name)
            for abi in ABIS for name in LIBS}


def prepare_engine():
    subprocess.run([sys.executable, ROOT / "scripts/prepare_native.py"], cwd=ROOT, check=True,
                   stdout=subprocess.DEVNULL)


def compile_native(tools, jobs, version_code):
    archive = tools / "android-ndk-r27d-linux.zip"
    with archive.open("rb") as src:
        if hashlib.file_digest(src, "sha1").hexdigest() != "22105e410cf29afcf163760cc95522b9fb981121":
            raise ValueError("Incorrect Android NDK archive")
    prepare_engine()
    before = native_inputs()
    work = ROOT / f"build-native/android{version_code}"
    work.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, STARDROID_ANDROID_TOOLS=str(tools))
    def build(abi):
        with (work / (abi + ".log")).open("w") as log:
            subprocess.run([sys.executable, ROOT / "scripts/build_native_engine.py", abi, "--skip-prepare"],
                           env=env, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT, check=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        list(pool.map(build, ABIS))
    if before != native_inputs():
        raise ValueError("Native build inputs changed during compilation")
    receipt = ROOT / f"validation/android-native{version_code}.json"
    receipt.write_text(json.dumps({"versionCode": version_code, "ndk": "r27d", "sources": before,
                                   "libraries": native_libraries()}, indent=2) + "\n")


def stage_android_inputs(dest):
    for name in ("app", "native-libs", "vendor/libsmacker"):
        shutil.copytree(ROOT / name, dest / name)
    (dest / "scripts").mkdir()
    shutil.copy2(ROOT / "scripts/package_android_offline.py", dest / "scripts/package_android_offline.py")


def sign(apk, output, config_file, tools, java):
    config = json.loads(config_file.read_text())
    key = Path(config["keystore"]).resolve()
    store_pass = Path(config["storePasswordFile"]).resolve()
    key_pass = Path(config["keyPasswordFile"]).resolve()
    if any(p.is_relative_to(ROOT) for p in (key, store_pass, key_pass, config_file)):
        raise ValueError("Keep signing secrets outside the source tree")
    env = dict(os.environ, JAVA_HOME=str(java))
    bt = tools / "android-15"
    cert = subprocess.check_output([java / "bin/keytool", "-J-XX:-UsePerfData", "-exportcert", "-keystore", key, "-storetype", config["type"],
                                    "-alias", config["alias"], "-storepass:file", store_pass])
    if hashlib.sha256(cert).hexdigest() != OWNER_CERT:
        raise ValueError("Signing key must match the installed app")
    subprocess.run([bt / "apksigner", "sign", "--ks", key, "--ks-type", config["type"],
                    "--ks-key-alias", config["alias"], "--ks-pass", "file:" + str(store_pass),
                    "--key-pass", "file:" + str(key_pass), "--v1-signing-enabled", "false",
                    "--v2-signing-enabled", "true", "--v3-signing-enabled", "true", "--v4-signing-enabled",
                    "false", "--out", output, apk], check=True, env=env)
    verified = subprocess.check_output([bt / "apksigner", "verify", "--verbose", "--print-certs", output], env=env, text=True)
    for expected in (OWNER_CERT, "Verified using v2 scheme (APK Signature Scheme v2): true",
                     "Verified using v3 scheme (APK Signature Scheme v3): true"):
        if expected not in verified:
            raise ValueError("Android package signature failed verification")
    subprocess.run([bt / "zipalign", "-c", "-P", "16", "4", output], check=True)


def payload(archive):
    if archive.testzip() is not None or len(archive.namelist()) != len(set(archive.namelist())):
        raise ValueError("Invalid APK ZIP")
    return {n: hashlib.sha256(archive.read(n)).hexdigest() for n in archive.namelist()}


def check_elf(data):
    start = struct.unpack_from("<Q", data, 32)[0]
    stride, count = struct.unpack_from("<HH", data, 54)
    segments = [start + n * stride for n in range(count)]
    loads = [s for s in segments if struct.unpack_from("<I", data, s)[0] == 1]
    if not loads:
        raise ValueError("ELF has no load segments")
    for s in loads:
        offset, address = struct.unpack_from("<QQ", data, s + 8)
        if struct.unpack_from("<Q", data, s + 48)[0] < 16384 or (address - offset) % 16384:
            raise ValueError("ELF segment has incorrect alignment")


def package(args, tools, java, version_code, version_name):
    # Regenerate headers when packaging a fresh source ZIP for the first time.
    if not (ROOT / "native-engine").is_dir():
        prepare_engine()
    native_receipt_path = ROOT / f"validation/android-native{version_code}.json"
    receipt = json.loads(native_receipt_path.read_text())
    if receipt["sources"] != native_inputs() or receipt["libraries"] != native_libraries():
        raise ValueError("Native inputs differ from compiled libraries. Rebuild native first.")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    check_tree_notices(ROOT)
    def android_sources():
        return {p.relative_to(ROOT).as_posix(): digest(p)
                for p in sorted((ROOT / "app").rglob("*")) if p.is_file()}
    source_inputs = android_sources()
    with tempfile.TemporaryDirectory(prefix=f"stardroid{version_code}-") as tmp:
        dest = Path(tmp)
        stage_android_inputs(dest)
        subprocess.run([sys.executable, dest / "scripts/package_android_offline.py", "--tools", tools,
                        "--java-home", java], cwd=dest, check=True)
        work = dest / "build-native/offline-apk"
        apk = work / "aligned-unsigned.apk"
        compiled = json.loads((work / "package-report.json").read_text())
        if compiled["apkSha256"] != digest(apk):
            raise ValueError("APK changed after compilation")
        signed = dest / "tested.apk"
        sign(apk, signed, args.config, tools, java)
        with zipfile.ZipFile(signed) as result, zipfile.ZipFile(apk) as unsigned:
            entries = payload(result)
            if entries != payload(unsigned):
                raise ValueError("Signing changed APK content")
            check_apk_notices(result)
            for name, expected in receipt["libraries"].items():
                if entries[name] != expected:
                    raise ValueError(f"Incorrect native library in APK: {name}")
                check_elf(result.read(name))
        if compiled["versionCode"] != version_code:
            raise ValueError("Wrong version code")
        if compiled["versionName"] != version_name:
            raise ValueError(f"Expected version {version_name}")
        variant = "default"
        app_sources = {str(p.relative_to(dest)): digest(p) for p in sorted((dest / "app").rglob("*")) if p.is_file()}
        checked = {"applicationId": compiled["applicationId"], "version": compiled["versionName"],
                   "versionCode": version_code, "variant": variant, "certificateSha256": OWNER_CERT,
                   "v2": True, "v3": True, "alignment16KiB": True,
                   "apkSha256": digest(signed), "apkBytes": signed.stat().st_size,
                   "libraries": receipt["libraries"], "nativeReceiptSha256": digest(native_receipt_path),
                   "androidInputs": app_sources, "unsignedPayload": entries}
        if source_inputs != android_sources():
            raise ValueError("Android sources changed while packaging. Run the package command again.")
        receipt_path = ROOT / "validation" / f"android-{variant}{version_code}.json"
        receipt_path.write_text(json.dumps(checked, indent=2) + "\n")
        shutil.copyfile(signed, args.output)
        print(args.output, checked["apkSha256"])


def main(version_code=215, version_name="1.9.34"):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tools", type=Path, default=Path(os.environ.get("STARDROID_ANDROID_TOOLS", ROOT / ".tools")))
    parser.add_argument("--java-home", type=Path)
    parser.add_argument("--build-native", action="store_true", help="Compile both ABIs and record inputs")
    parser.add_argument("--jobs", type=int, choices=(1, 2), default=1)
    parser.add_argument("--config", type=Path, help="External owner signing configuration")
    parser.add_argument("--output", type=Path, help="Signed APK destination")
    args = parser.parse_args()
    tools = args.tools.resolve()
    java = (args.java_home or tools / "jdk-17.0.21+9").resolve()
    if args.build_native:
        compile_native(tools, args.jobs, version_code)
    if args.output and args.config:
        args.config = args.config.resolve()
        args.output = args.output.resolve()
        package(args, tools, java, version_code, version_name)
    elif args.output or args.config or not args.build_native:
        parser.error("Supply both --output and --config to package an APK.")


if __name__ == "__main__":
    main()
