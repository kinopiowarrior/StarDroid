#!/usr/bin/env python3
"""Check that updated peers can join and older peers stop during the handshake."""
import argparse
import hashlib
import json
import os
import re
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
JAVA_CLASSES = (
    'PortText', 'MatchSetup', 'RoomProtocol', 'RoomSnapshot', 'RoomMatch',
    'NearbyProtocol', 'NearbyMapCodec', 'NearbyMatch', 'MatchSnapshot',
    'EudPause104', 'PlayerNames96', 'CoreDataDiagnostics139',
)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--json-jar', type=Path, required=True, help='org.json 20240303 JAR')
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/protocol169')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/protocol169.json')
    args = parser.parse_args()
    java_source = ROOT / 'app/src/main/java/org/openbw/androidtest'
    java_files = [java_source / (name + '.java') for name in JAVA_CLASSES]
    java_files.append(ROOT / 'tests/BuildCompatibility169Test.java')
    sources = [*java_files, Path(__file__).resolve(), ROOT / 'native/replay.h']
    assert re.search(r'ENGINE\s*=\s*169\s*;', (ROOT / 'native/replay.h').read_text()), 'Replay/simulation compatibility marker mismatch'
    hashes = {str(path.relative_to(ROOT)): digest(path) for path in sources}
    args.output.mkdir(parents=True, exist_ok=True)
    locale = args.output / 'GameLocales149.java'
    locale.write_text('package org.openbw.androidtest; final class GameLocales149 { static String installedText(String s){return null;} }')
    java_files.append(locale)
    subprocess.run([args.java_home / 'bin/javac', '--release', '8', '-encoding', 'UTF-8',
                    '-cp', args.json_jar, '-d', args.output, *java_files], check=True)
    result = subprocess.run([args.java_home / 'bin/java', '-cp',
                             os.pathsep.join(map(str, (args.output, args.json_jar))),
                             'org.openbw.androidtest.BuildCompatibility169Test', '169', '169'],
                            text=True, capture_output=True, check=True)
    summary = json.loads(next(line[7:] for line in result.stdout.splitlines() if line.startswith('RESULT ')))
    if not summary['passed'] or hashes != {str(p.relative_to(ROOT)): digest(p) for p in sources}:
        raise RuntimeError('Protocol checks failed or source changed during test')
    report = {'passed': True, 'build': 169, 'roles': ['host', 'guest'], 'checks': summary['checks'], 'handshakes': summary['handshakes'], 'sourceSha256': hashes,
              'jsonJarSha256': digest(args.json_jar), 'acceptedNearby': 169, 'acceptedRoom': 169,
              'rejectedNearby': [168, 167, 166, 165, 164, 163, 162, 161, 160, 159, 158, 151, 137], 'rejectedRoom': [168, 167, 166, 165, 164, 163, 162, 161, 160, 159, 158, 151, 87],
              'scope': 'Actual current match/protocol classes accept 169 peers and reject historical 168/167/166/165/164/163/162/161/160/159/158/151/137/87 HELLO messages on host and guest before simulation. Host JVM with inactive optional localization adapter and fake engine; no radio. The replay/simulation compatibility marker is 169; this test does not execute the native replay reader.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(result.stdout, end='')


if __name__ == '__main__':
    main()
