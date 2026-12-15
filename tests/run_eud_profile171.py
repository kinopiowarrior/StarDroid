#!/usr/bin/env python3
"""Test exact Poker CHK recognition and the actual UI preference getter methods."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'app/src/main/java/org/openbw/androidtest'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--json-jar', type=Path, required=True)
    parser.add_argument('--scenario', type=Path, action='append', required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/eud-profile171')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/eud-profile171.json')
    args = parser.parse_args()
    out = args.output.resolve()
    classes = out / 'classes'
    classes.mkdir(parents=True, exist_ok=True)
    java = [SOURCE / (name + '.java') for name in ('MatchSetup', 'EudMapProfile171')]
    surface = SOURCE / 'NativeSurface.java'
    template = ROOT / 'tests/EudProfile171Test.java.in'
    before = {p.relative_to(ROOT).as_posix(): sha(p) for p in [*java, surface, template, Path(__file__)]}
    text = surface.read_text()
    methods = []
    for signature in ('private int preferredEudTiming(File map)',
                      'private int preferredEudOptions109(File map)',
                      'private int preferredEudProfile171(File map)'):
        start = text.index('  ' + signature)
        end = text.index('\n  }', start) + len('\n  }')
        methods.append(text[start:end])
    # Verify the cached profile is populated from the very CHK parsed for this map.
    inspect = text[text.index('  private void inspectMap('):text.index('  private void validateCustomSetup(')]
    assert 'customMapProfile171=EudMapProfile171.identify(chk);' in inspect
    clear = text[text.index('  private void clearMapPreview113()'):text.index('  private void refreshMapBrowser113()')]
    assert 'inspectedMap107=null;customMapProfile171=EudMapProfile171.DEFAULT;' in clear
    generated = out / 'EudProfile171Test.java'
    generated.write_text(template.read_text().replace('__PRODUCTION_METHODS__', '\n'.join(methods)))
    jar = args.json_jar.resolve()
    assert sha(jar) == '3cf6cd6892e32e2b4c1c39e0f52f5248a2f5b37646fdfbb79a66b46b618414ed'
    fixtures = [{'name': p.name, 'bytes': p.stat().st_size, 'sha256': sha(p)} for p in args.scenario]
    log = ''
    commands = [
        [args.java_home / 'bin/javac', '--release', '8', '-encoding', 'UTF-8', '-cp', jar,
         '-d', classes, *java, generated],
        [args.java_home / 'bin/java', '-cp', str(classes) + os.pathsep + str(jar),
         'org.openbw.androidtest.EudProfile171Test', *args.scenario],
    ]
    for command in commands:
        run = subprocess.run(list(map(str, command)), capture_output=True, text=True, timeout=180)
        log += run.stdout + run.stderr
        (out / 'run.log').write_text(log)
        if run.returncode:
            raise RuntimeError(log[-6000:])
    result = json.loads(next(line[7:] for line in log.splitlines() if line.startswith('RESULT ')))
    assert all(sha(ROOT / name) == digest for name, digest in before.items()), 'Sources changed during test'
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(dict(passed=True, version='1.8.29', result=result,
        sourceSha256=before, fixtures=fixtures, scope='Actual scenario CHKs and extracted production UI preference getters, production MatchSetup serialization. Android UI taps/storage not exercised.'), indent=2) + '\n')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
