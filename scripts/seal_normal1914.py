#!/usr/bin/env python3
"""Assemble the 1.9.14 source ZIP from a verified test APK and the 1.9.13 source."""
import argparse
import hashlib
import json
from pathlib import Path
import stat
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE = "StarDroid-1.9.13"
LABEL = "StarDroid-1.9.14"
KNOWN = set((ROOT / "scripts/source-additions1914.txt").read_text(encoding="utf-8").splitlines())
from distribution_notices import check_apk_notices, check_source_archive
MANIFEST = "NATIVE-BUILD.json"
SNAPSHOT = "SOURCE-SNAPSHOT.json"
ABIS = ("arm64-v8a", "x86_64")
LIBRARIES = ("libopenbw.so", "libsmacker.so", "libstardroid_archive.so")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def write_json(name, value):
    (ROOT / name).write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8")


def load_json(name):
    return json.loads((ROOT / name).read_text(encoding="utf-8"))


def file_hash(name):
    path = ROOT / name
    if path.resolve() != ROOT / name or not path.is_file():
        raise ValueError(f"Missing or linked source file: {name}")
    return digest(path.read_bytes())


def assemble(opts):
    base_sha = digest(opts.base.read_bytes())
    if base_sha != "3f55b599c83d8811cc9a92d9023b92d64fef0f56bef3048a2f9a435e79d435e8":
        raise ValueError("Supply the verified 1.9.13 source ZIP")
    with zipfile.ZipFile(opts.base) as baseline:
        old = {}
        modes = {}
        for entry in baseline.infolist():
            if entry.is_dir():
                continue
            prefix, slash, name = entry.filename.partition("/")
            if prefix != BASE or not slash or name in old:
                raise ValueError("Unexpected baseline layout")
            old[name] = digest(baseline.read(entry))
            modes[name] = entry.external_attr >> 16
        metadata = json.loads(baseline.read(f"{BASE}/{MANIFEST}"))
    if metadata["version"] != "1.9.13" or metadata["versionCode"] != 194:
        raise ValueError("Unexpected baseline version")
    expected = set(old) | KNOWN
    native = {f"native-libs/{abi}/{lib}": file_hash(f"native-libs/{abi}/{lib}")
              for abi in ABIS for lib in LIBRARIES}
    with zipfile.ZipFile(opts.apk) as apk:
        check_apk_notices(apk)
        packaged = {n.replace("lib/", "native-libs/", 1): digest(apk.read(n))
                    for n in apk.namelist() if n.startswith("lib/") and n.endswith(".so")}
        for name in ("SC4J.txt", "SC4J-SCR-NOTICE.txt", "Apache-2.0.txt"):
            asset = f"assets/licenses/{name}"
            if digest(apk.read(asset)) != file_hash(f"app/src/main/{asset}"):
                raise ValueError(f"APK license differs from source: {name}")
    signed = load_json("validation/normal1914-signed-package.json")
    if not (signed["passed"] and signed["version"] == "1.9.14" and signed["build"] == 195 and
            signed["apkSha256"] == digest(opts.apk.read_bytes()) and
            signed["packageReceiptSha256"] == file_hash("validation/normal1914-android-package.json") and
            native == packaged):
        raise ValueError("Release APK, signature receipt and native libraries must agree")
    if not (ROOT / "VALIDATION.md").read_text().startswith("# StarDroid 1.9.14 validation"):
        raise ValueError("Current validation summary is required")
    hashes = {name: file_hash(name) for name in sorted(expected - {SNAPSHOT, MANIFEST})}
    changed = sorted(name for name, value in hashes.items() if old.get(name) != value)
    current_reports = {name: hashes[name] for name in changed if name.startswith("validation/")}
    historical_reports = {name: value for name, value in old.items() if name.startswith("validation/")}
    revised_receipts = historical_reports.keys() & current_reports.keys()
    if revised_receipts:
        raise ValueError(f"Historical validation receipts changed: {sorted(revised_receipts)}")
    prepared_paths = set(metadata["preparedEngineSources"])
    patch = (ROOT / "patches/native-backlog195.patch").read_text().splitlines()
    prepared_paths.update(line[6:] for line in patch if line.startswith("+++ b/"))
    prepared = {name: file_hash(f"native-engine/{name}") for name in sorted(prepared_paths)}
    write_json(MANIFEST, {
        "projectName": "StarDroid", "version": "1.9.14", "versionCode": 195,
        "previousVersionCode": 194, "baseSourceSha256": base_sha,
        "nativeSimulationVersion": 195, "nearbyProtocolBuild": 195,
        "multiplayerProtocolBuild": 195, "saveSchema": 29,
        "readableSaveSchemas": {"minimum": 1, "maximum": 29},
        "apk": signed, "nativeLibraries": native,
        "nativeLibraryMethod": "Both OpenBW builds use the prepared engine. All six archived library hashes match the signed APK.",
        "validation": current_reports, "inheritedValidation": historical_reports,
        "preparedEngineSources": prepared,
        "changedFiles": changed, "removedFiles": [],
        "sources": hashes,
        "inventoryScope": "sources excludes both generated manifests. SOURCE-SNAPSHOT.json also covers NATIVE-BUILD.json.",
        "limitations": ["See the current validation section in VALIDATION.md for test coverage and remaining device checks."],
    })
    hashes[MANIFEST] = file_hash(MANIFEST)
    write_json(SNAPSHOT, {
        "format": 2, "label": LABEL, "baseLabel": BASE, "baseArchiveSha256": base_sha,
        "baseSnapshotSha256": old[SNAPSHOT],
        "baseCommit": (ROOT / "SOURCE-COMMIT.txt").read_text().splitlines()[0],
        "workingTreeChanges": sorted([MANIFEST, *changed]), "workingTreeRemovals": [],
        "files": dict(sorted(hashes.items())),
    })
    hashes[SNAPSHOT] = file_hash(SNAPSHOT)
    opts.output.parent.mkdir(parents=True, exist_ok=True)
    staged = opts.output.with_suffix(".tmp")
    try:
        with zipfile.ZipFile(staged, "w", compression=zipfile.ZIP_DEFLATED) as archive:
            for name, sha in sorted(hashes.items()):
                data = (ROOT / name).read_bytes()
                if digest(data) != sha:
                    raise ValueError(f"Source changed during assembly: {name}")
                info = zipfile.ZipInfo(f"{LABEL}/{name}", (1980, 1, 1, 0, 0, 0))
                info.create_system = 3
                info.external_attr = modes.get(name, stat.S_IFREG | 0o644) << 16
                archive.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=6)
        with zipfile.ZipFile(staged) as archive:
            check_source_archive(archive, LABEL)
            actual = {entry.filename: digest(archive.read(entry)) for entry in archive.infolist()}
            if actual != {f"{LABEL}/{name}": sha for name, sha in hashes.items()}:
                raise ValueError("Source ZIP verification failed")
            for name, sha in packaged.items():
                if actual[f"{LABEL}/{name}"] != sha:
                    raise ValueError(f"Packaged binary mismatch: {name}")
        staged.replace(opts.output)
    finally:
        staged.unlink(missing_ok=True)
    print(json.dumps({"archive": opts.output.name, "files": len(hashes),
                      "sha256": digest(opts.output.read_bytes()), "nativeLibraries": native}, indent=2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", type=Path, required=True)
    parser.add_argument("--apk", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    assemble(parser.parse_args())
