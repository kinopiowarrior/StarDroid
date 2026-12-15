#!/usr/bin/env python3
"""Exercise the production Android document adapter using host provider doubles."""
from pathlib import Path
import argparse
import hashlib
import json
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'app/src/main/java/org/openbw/androidtest'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/import-documents128.json')
    args = parser.parse_args()
    output = args.output.resolve()
    assert not output.is_relative_to(ROOT), 'Generated host files must remain outside source'
    output.mkdir(parents=True, exist_ok=True)
    classes = output / 'classes'
    if classes.exists():
        shutil.rmtree(classes)
    classes.mkdir()
    stub = output / 'NativeArchive.java'
    stub.write_text((ROOT / 'tests/ArchiveImports128NativeStub.java.in').read_text())
    production = [SRC / (n + '.java') for n in ['ArchiveImports', 'ZipImportBounds', 'ImportDocuments']]
    tests = [ROOT / 'tests/ImportDocuments128Test.java', *sorted((ROOT / 'tests/import_documents128').rglob('*.java'))]
    tracked = production + tests + [ROOT / 'tests/ArchiveImports128NativeStub.java.in', Path(__file__)]
    hashes = lambda: {str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest() for p in tracked}
    before = hashes()
    compile_run = subprocess.run([str(args.java_home / 'bin/javac'), '--release', '8', '-encoding', 'UTF-8', '-d', str(classes), *map(str, production + tests), str(stub)], capture_output=True, text=True)
    (output / 'compile.log').write_text(compile_run.stdout + compile_run.stderr)
    if compile_run.returncode:
        raise RuntimeError(compile_run.stdout + compile_run.stderr)
    run = subprocess.run([str(args.java_home / 'bin/java'), '-Xmx256m', '-cp', str(classes), 'org.openbw.androidtest.ImportDocuments128Test'], capture_output=True, text=True, timeout=60)
    (output / 'run.log').write_text(run.stdout + run.stderr)
    print(run.stdout + run.stderr, end='')
    run.check_returncode()
    result = json.loads(next(line[7:] for line in run.stdout.splitlines() if line.startswith('RESULT ')))
    assert before == hashes(), 'Production/test sources changed during verification'
    report = {**result, 'sourceSha256': before, 'inputsUnchangedDuringExecution': True,
              'testCases': [line[5:] for line in run.stdout.splitlines() if line.startswith('PASS ')],
              'scope': 'Production ImportDocuments selection, lazy URI Sources, multipart grouping and persistable-read ownership. Host Android URI/Intent/provider/cursor doubles; no physical provider or Activity session.',
              'physicalAndroidTested': False}
    args.report.write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
