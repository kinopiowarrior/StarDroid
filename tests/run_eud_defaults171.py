#!/usr/bin/env python3
"""Exercise the current preference reader, setup migration and production transports."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'app/src/main/java/org/openbw/androidtest'
PRODUCTION = ('MatchSetup', 'RoomProtocol', 'RoomSnapshot', 'RoomMatch',
              'NearbyProtocol', 'NearbyMapCodec', 'NearbyMatch', 'MatchSnapshot',
              'EudPause104', 'PlayerNames96', 'EudMapProfile171', 'CoreDataDiagnostics139')


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--json-jar', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/eud-defaults171')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/eud-defaults171.json')
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    classes = out / 'classes'
    classes.mkdir(exist_ok=True)
    template = ROOT / 'tests/EudDefaults171Test.java.in'
    surface = SOURCE / 'NativeSurface.java'
    java = [SOURCE / (name + '.java') for name in PRODUCTION]
    java += [ROOT / 'tests/RoomMatchTest.java', ROOT / 'tests/MultiplayerOptions171Test.java']
    tracked = [*java, surface, template, Path(__file__)]
    before = {p.relative_to(ROOT).as_posix(): sha(p) for p in tracked}
    jar = args.json_jar.resolve()
    assert sha(jar) == '3cf6cd6892e32e2b4c1c39e0f52f5248a2f5b37646fdfbb79a66b46b618414ed'

    text = surface.read_text()
    start = text.index('  private int preferredEudOptions109(File map) {')
    end = text.index('\n  }', start) + len('\n  }')
    method = text[start:end]
    profile_start = text.index('  private int preferredEudProfile171(File map) {')
    profile_end = text.index('\n  }', profile_start) + len('\n  }')
    method += '\n' + text[profile_start:profile_end]
    generated = out / 'EudDefaults171Test.java'
    generated.write_text(template.read_text().replace('__PREFERRED_EUD_OPTIONS_METHOD__', method))
    commands = [
        [args.java_home / 'bin/javac', '--release', '8', '-encoding', 'UTF-8',
         '-cp', jar, '-d', classes, *java, generated],
        [args.java_home / 'bin/java', '-cp', str(classes) + os.pathsep + str(jar),
         'org.openbw.androidtest.EudDefaults171Test'],
    ]
    output = ''
    for command in commands:
        result = subprocess.run(list(map(str, command)), capture_output=True, text=True, timeout=180)
        output += result.stdout + result.stderr
        (out / 'run.log').write_text(output)
        if result.returncode:
            raise RuntimeError(output[-6000:])
    result = json.loads(next(line[7:] for line in output.splitlines() if line.startswith('RESULT ')))
    assert all(sha(ROOT / name) == digest for name, digest in before.items()), 'Sources changed during test'
    version = re.search(r"versionName '([^']+)'", (ROOT / 'app/build.gradle').read_text()).group(1)
    report = dict(passed=result['passed'], version=version, sourceSha256=before,
                  jsonJarSha256=sha(jar), preferenceMethodSha256=hashlib.sha256(method.encode()).hexdigest(),
                  result=result, scope='Production Java EUD preference getter, MatchSetup, RoomMatch and NearbyMatch on host transport harnesses. Physical Android preference storage and radios were not exercised.')
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
