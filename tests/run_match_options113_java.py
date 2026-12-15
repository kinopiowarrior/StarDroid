#!/usr/bin/env python3
"""Compile current production multiplayer classes and verify build113 Match Options."""
from pathlib import Path
import argparse
import datetime
import hashlib
import json
import os
import re
import shutil
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
JAVA_NAMES = (
    'PortText', 'MatchSetup', 'RoomProtocol', 'RoomSnapshot', 'RoomMatch', 'NearbyProtocol',
    'NearbyMapCodec', 'NearbyMatch', 'MatchSnapshot', 'EudPause104', 'PlayerNames96',
)
TEST_NAMES = ('RoomMatchTest', 'MatchOptions113Test')


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--json-jar', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/match_options113')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/match_options113.json')
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    classes = out / 'java'
    if classes.exists():
        shutil.rmtree(classes)
    classes.mkdir()
    source = ROOT / 'app/src/main/java/org/openbw/androidtest'
    java_files = [source / (name + '.java') for name in JAVA_NAMES]
    java_files += [ROOT / 'tests' / (name + '.java') for name in TEST_NAMES]
    tracked = [*java_files, Path(__file__), ROOT / 'app/build.gradle', source / 'NativeSurface.java', ROOT / 'app/src/main/assets/native/ui-languages.tsv']

    def snapshot():
        return {p.relative_to(ROOT).as_posix(): sha(p) for p in sorted(tracked)}

    before = snapshot()
    jar = args.json_jar.resolve()
    inputs = {str(jar): sha(jar)}
    assert inputs[str(jar)] == '3cf6cd6892e32e2b4c1c39e0f52f5248a2f5b37646fdfbb79a66b46b618414ed', 'Unexpected org.json dependency'
    assert re.search(r'versionCode\s+113\b', (ROOT / 'app/build.gradle').read_text()), 'Expected Android build113'
    steps = []

    def run(name, command):
        command = list(map(str, command))
        started = time.monotonic()
        result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True,
                                encoding='utf-8', errors='replace', timeout=180)
        log = out / (name + '.log')
        log.write_text(result.stdout + result.stderr)
        row = dict(name=name, command=command, exitCode=result.returncode,
                   passed=result.returncode == 0, seconds=round(time.monotonic() - started, 3),
                   log=str(log), logSha256=sha(log))
        for line in result.stdout.splitlines():
            if line.startswith('RESULT '):
                row['summary'] = json.loads(line[7:])
        retained = re.search(r'PASS (\d+) multi-device checks', result.stdout)
        if retained:
            row['retainedRoomChecks'] = int(retained[1])
        steps.append(row)
        print(name, 'PASS' if row['passed'] else 'FAIL', flush=True)
        if not row['passed']:
            print(log.read_text()[-6000:], flush=True)
        return row['passed']

    okay = run('java-version', [args.java_home / 'bin/java', '-version'])
    if okay:
        okay = run('compile', [args.java_home / 'bin/javac', '--release', '8',
                   '-encoding', 'UTF-8', '-cp', jar, '-d', classes, *java_files])
    if okay:
        for name in ('MatchOptions113Test', 'RoomMatchTest'):
            okay = run(name, [args.java_home / 'bin/java', '-cp',
                       str(classes) + os.pathsep + str(jar),
                       'org.openbw.androidtest.' + name]) and okay
    generated = {str(p): sha(p) for p in sorted(classes.rglob('*.class'))}
    stable = before == snapshot()
    unchanged = all(sha(path) == digest for path, digest in inputs.items())
    report = dict(testedBuild=113, passed=okay and stable and unchanged and bool(generated),
                  createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                  sourceSha256=before, inputSha256=inputs, generatedInputSha256=generated,
                  sourcesUnchangedDuringRun=stable, inputsUnchangedDuringRun=unchanged,
                  compiledJavaSources=[p.relative_to(ROOT).as_posix() for p in java_files],
                  steps=steps,
                  scope='All16 option masks round-trip production setup JSON/copy, Room82 host edits and readiness invalidation, countdown/play/resume/closed guards, UMS Hero prohibition, Nearby113 configuration, actual transport save barriers and restored-engine option matching. Genuine native mechanics and save/replay checks are separate. Historical RoomMatchTest remains unchanged and covers two to eight devices.',
                  limits=['Host Java transport and engine harnesses; not physical Android, Wi-Fi or Bluetooth tests.',
                          'Native UMS simulation and genuine save migration require separate current-build receipts.'])
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
