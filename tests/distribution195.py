"""Check each required notice through the same validation entry point used for shipping."""
import json
from pathlib import Path
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
from distribution_notices import INVENTORY, check_entries, check_apk_notices, check_source_archive

def verify_removal(section, read):
    names = json.loads(INVENTORY.read_text())[section]
    for omitted in names:
        def without(path):
            if path == omitted:
                raise KeyError(path)
            return read(path)
        try:
            check_entries(section, without)
        except ValueError as exc:
            if str(exc) != f"Missing distribution notice: {omitted}":
                raise
        else:
            raise AssertionError(f"Accepted missing notice: {omitted}")
    return len(names)

if __name__ == "__main__":
    with ZipFile(sys.argv[1]) as apk, ZipFile(sys.argv[2]) as source:
        check_apk_notices(apk)
        check_source_archive(source, "StarDroid-1.9.14")
        tested = {
            "apk": verify_removal("apk", apk.read),
            "source": verify_removal("source", lambda name: source.read("StarDroid-1.9.14/" + name))
        }
        print(json.dumps({"passed": True, "deliberateRemovalsCaught": tested}))
