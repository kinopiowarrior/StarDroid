"""Rebuild the shipped source ZIP from an immutable tree under two timestamp populations."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()

def main(artifacts, baseline):
    artifacts = artifacts.resolve()
    shipped = artifacts / "StarDroid-1.9.18-source.zip"
    expected = digest(shipped)
    masks = [(946684800, 31536000, 11), (1577836800, 30 * 31536000, 67)]
    with TemporaryDirectory() as temp:
        td = Path(temp)
        with ZipFile(shipped) as archive:
            archive.extractall(td)
        tree = td / "StarDroid-1.9.18"
        subprocess.run([sys.executable, "scripts/prepare_native.py"], cwd=tree, check=True,
                       stdout=sys.stderr)
        source_names = sorted(p for p in tree.rglob("*") if p.is_file())
        before_hash = {str(p.relative_to(tree)):digest(p) for p in source_names}
        runs = []
        for index, (start, span, stride) in enumerate(masks):
            stamps=[]
            for i,path in enumerate(source_names):
                sec=start + (i * stride * 7919) % span
                os.utime(path,(sec,sec))
                stamps.append(int(path.stat().st_mtime))
            output = td / f"timestamp-{index}.zip"
            result=subprocess.run([sys.executable,"scripts/seal_normal1918.py",
                       "--base", baseline.resolve(),
                       "--apk",artifacts/"StarDroid-1.9.18.apk","--output",output],
                       cwd=tree,check=True,stdout=subprocess.PIPE,text=True)
            actual = digest(output)
            assert expected == actual, (expected,actual)
            assert before_hash == {str(p.relative_to(tree)):digest(p) for p in source_names}
            runs.append(dict(sha256=actual,sourceFilesRetimed=len(stamps),minimumMtime=min(stamps),
                             maximumMtime=max(stamps),distinctMtimes=len(set(stamps)),
                             archiveFiles=json.loads(result.stdout)["files"]))
        return dict(passed=True,shippedSha256=expected,runs=runs,
                    scope="Frozen source, prepared OpenBW, both prebuilt native ABIs and exact signed APK. The native compiler and signing process were not tested for reproducibility.")

if __name__=="__main__":
    print(json.dumps(main(Path(sys.argv[1]),Path(sys.argv[2])),indent=2))
