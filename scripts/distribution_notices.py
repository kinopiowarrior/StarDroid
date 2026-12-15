"""Verify the notice inventory used by the Android packager and source sealer."""
import hashlib
import json
from pathlib import Path

INVENTORY = Path(__file__).with_name("distribution_notices.json")

def check_entries(section, read):
    expected = json.loads(INVENTORY.read_text(encoding="utf-8"))[section]
    for name, expected_hash in expected.items():
        try:
            data = read(name)
        except (KeyError, FileNotFoundError) as exc:
            raise ValueError(f"Missing distribution notice: {name}") from exc
        if hashlib.sha256(data).hexdigest() != expected_hash:
            raise ValueError(f"Distribution notice differs from reviewed text: {name}")

def check_tree_notices(root):
    check_entries("source", lambda name: (root / name).read_bytes())

def check_apk_notices(archive):
    check_entries("apk", archive.read)

def check_source_archive(archive, prefix):
    check_entries("source", lambda name: archive.read(f"{prefix}/{name}"))
