#!/usr/bin/env python3
"""Rebuild and package the original map and its reproducible source, without game data."""
from __future__ import annotations
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
MAP = "dist/DeadMansOrbit-PokerDefense-v1.scx"
ARCHIVE = "dist/DeadMansOrbit-map-source-v1.zip"
MANIFEST = "docs/DEAD_MANS_ORBIT_SOURCE118.json"
PREFIX = "DeadMansOrbit-source/"
FILES = (
    "scripts/create_orbit118.py",
    "scripts/orbit_layout118.py",
    "scripts/package_orbit118.py",
    "docs/DEAD_MANS_ORBIT118.md",
    "docs/DEAD_MANS_ORBIT_RUNTIME118.json",
    "docs/DEAD_MANS_ORBIT_CONTRACT118.json",
)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    subprocess.run([
        sys.executable, str(ROOT / "scripts/create_orbit118.py"),
        "--output", str(ROOT / MAP),
        "--manifest", str(ROOT / "docs/DEAD_MANS_ORBIT_RUNTIME118.json"),
        "--contract", str(ROOT / "docs/DEAD_MANS_ORBIT_CONTRACT118.json"),
    ], cwd=ROOT, check=True)
    file_bytes = {name: (ROOT / name).read_bytes() for name in FILES}
    manifest = {
        "schemaVersion": 1,
        "title": "Dead Man's Orbit - Poker Defense",
        "license": "CC0-1.0",
        "mapPath": MAP,
        "mapSha256": digest((ROOT / MAP).read_bytes()),
        "sourceArchive": ARCHIVE,
        "archivePrefix": PREFIX,
        "files": {name: digest(data) for name, data in file_bytes.items()},
        "reproductionCommand": [
            "python3", "scripts/create_orbit118.py", "--output", "{output}"
        ],
        "reproductionWorkingDirectory": PREFIX.rstrip("/"),
        "requirements": "Python 3.8+ standard library; no game archives or private helpers",
    }
    (ROOT / MANIFEST).write_text(json.dumps(manifest, indent=2) + "\n")
    with zipfile.ZipFile(ROOT / ARCHIVE, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as out:
        for name, data in file_bytes.items():
            info = zipfile.ZipInfo(PREFIX + name, (2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            info.create_system = 3
            out.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    print(json.dumps({
        "mapSha256": manifest["mapSha256"],
        "sourceSha256": digest((ROOT / ARCHIVE).read_bytes()),
        "sourceFiles": len(FILES),
        "sourceManifest": MANIFEST,
    }))


if __name__ == "__main__":
    main()
