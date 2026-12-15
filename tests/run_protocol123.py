#!/usr/bin/env python3
"""Check that updated peers can join and older peers stop during the handshake."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
JAVA_CLASSES = (
    'PortText', 'MatchSetup', 'RoomProtocol', 'RoomSnapshot', 'RoomMatch',
    'NearbyProtocol', 'NearbyMapCodec', 'NearbyMatch', 'MatchSnapshot',
    'EudPause104', 'PlayerNames96',
)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--json-jar', type=Path, required=True, help='org.json 20240303 JAR')
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/protocol123')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/protocol123.json')
    args = parser.parse_args()
    java_source = ROOT / 'app/src/main/java/org/openbw/androidtest'
    java_files = [java_source / (name + '.java') for name in JAVA_CLASSES]
    java_files.append(ROOT / 'tests/BuildCompatibility118Test.java')
    sources = [*java_files, Path(__file__).resolve()]
    hashes = {str(path.relative_to(ROOT)): digest(path) for path in sources}
    args.output.mkdir(parents=True, exist_ok=True)
    subprocess.run([args.java_home / 'bin/javac', '--release', '8', '-encoding', 'UTF-8',
                    '-cp', args.json_jar, '-d', args.output, *java_files], check=True)
    result = subprocess.run([args.java_home / 'bin/java', '-cp',
                             os.pathsep.join(map(str, (args.output, args.json_jar))),
                             'org.openbw.androidtest.BuildCompatibility118Test', '123', '86'],
                            text=True, capture_output=True, check=True)
    summary = json.loads(next(line[7:] for line in result.stdout.splitlines() if line.startswith('RESULT ')))
    if not summary['passed'] or hashes != {str(p.relative_to(ROOT)): digest(p) for p in sources}:
        raise RuntimeError('Protocol checks failed or source changed during test')
    report = {'passed': True, 'build': 123, 'checks': summary['checks'], 'sourceSha256': hashes,
              'jsonJarSha256': digest(args.json_jar), 'acceptedNearby': 123, 'acceptedRoom': 86,
              'rejectedNearby': [117, 116], 'rejectedRoom': [85, 84],
              'scope': 'Current and older HELLO messages on both host and guest. Host JVM, no radio.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(result.stdout, end='')


if __name__ == '__main__':
    main()
