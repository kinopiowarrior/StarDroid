#!/usr/bin/env python3
"""Validate Carbot imports/views using caller-owned CASC assets and production Java/native code."""
import argparse
import datetime
import hashlib
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
NAMES = 'Hd2SpritePack CarbotPack141 RemasteredPack ZipImportBounds ArchiveImports NativeArchive'.split()


def sha(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--jdk', type=Path, required=True)
    parser.add_argument('--json-jar', type=Path, required=True)
    parser.add_argument('--generation', type=Path, required=True)
    parser.add_argument('--carbot-source', type=Path, required=True)
    parser.add_argument('--work', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/carbot-import141.json')
    args = parser.parse_args()
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=True)
    if any(work.iterdir()):
        raise SystemExit('--work must be empty')
    app = ROOT / 'app/src/main/java/org/openbw/androidtest'
    java = [app / (name + '.java') for name in NAMES]
    java += [ROOT / 'tests/CarbotImport141Test.java']
    java += [ROOT / 'tests' / ('RemasteredImport' + str(version) + 'Test.java') for version in (126, 127, 128)]
    deps = subprocess.check_output(['g++', '-std=c++17', '-MM', 'tests/remastered_pack_validate128.cpp'], cwd=ROOT, text=True)
    native = [ROOT / p for p in deps.replace('\\\n', '').split(':', 1)[1].split()]
    sources = sorted(set(java + native + [Path(__file__).resolve(), ROOT / 'native/remastered/casc_import.cpp']))
    before = {str(p.relative_to(ROOT)): sha(p) for p in sources}
    steps = []

    def run(label, command):
        result = subprocess.run(list(map(str, command)), cwd=ROOT, capture_output=True, text=True, timeout=600)
        log = work / (str(len(steps)) + '.log')
        log.write_text(result.stdout + result.stderr)
        if result.returncode:
            raise RuntimeError(label + ':\n' + (result.stdout + result.stderr)[-5000:])
        rows = [json.loads(line[7:]) for line in result.stdout.splitlines() if line.startswith('RESULT ')]
        steps.append({'name': label, 'result': rows[-1] if rows else None, 'logSha256': sha(log)})
        print(label, rows[-1] if rows else 'PASS', flush=True)
        return rows[-1] if rows else None

    classes = work / 'classes'
    classes.mkdir()
    run('compile real importers', [args.jdk / 'bin/javac', '--release', '8', '-encoding', 'UTF-8', '-cp', args.json_jar, '-d', classes, *java])
    validator = work / 'validate'
    run('compile real native sprite validator', ['g++', '-std=c++17', '-O2', ROOT / 'tests/remastered_pack_validate128.cpp', '-o', validator])
    prefix = [args.jdk / 'bin/java', '-Xmx256m', '-ea', '-cp', str(classes) + ':' + str(args.json_jar.resolve())]
    authentic = run('actual Carbot data, aliases, failure isolation and normalization', prefix + ['org.openbw.androidtest.CarbotImport141Test', args.generation.resolve(), work / 'fixtures', validator])
    paths = work / 'paths.txt'
    paths.write_text('\n'.join(sorted(str(p.relative_to(args.generation)) for p in args.generation.rglob('*') if p.is_file() and not p.relative_to(args.generation).as_posix().startswith(('classic/', 'carbot-render141/')) and p.name not in ('source-build.info', 'pack-info.txt'))) + '\n')
    legacy = run('all legacy ZIP/shared archive transaction regressions', prefix + ['org.openbw.androidtest.RemasteredImport128Test', work / 'legacy', paths])
    imported = []
    for path in args.carbot_source.rglob('*'):
        if not path.is_file():
            continue
        relative = path.relative_to(args.carbot_source).as_posix()
        output = args.generation / relative
        if output.is_file():
            assert sha(path) == sha(output), relative
            imported.append({'path': relative, 'bytes': output.stat().st_size, 'sha256': sha(output)})
    assert len(imported) > 1500, 'Actual CASC Carbot import unexpectedly incomplete'
    assert before == {str(p.relative_to(ROOT)): sha(p) for p in sources}, 'Production sources changed during validation'
    report = {
        'passed': True, 'build': 141,
        'createdUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'authentic': authentic, 'legacy': legacy,
        'importedCarbotFiles': len(imported),
        'importedCarbotBytes': sum(row['bytes'] for row in imported),
        'independentExtractComparisonSha256': hashlib.sha256(json.dumps(imported, sort_keys=True).encode()).hexdigest(),
        'scope': 'Production importer and normalized immutable Carbot render view with authentic caller-owned CASC assets; image aliases and intentional shadow suppression; terrain/UI/portrait structural checks; hard-link sharing; missing/corrupt optional assets; cancellation and legacy archive transactions.',
        'steps': steps, 'sourceSha256': before,
        'limitations': ['Texture/movie import checks validate structure; actual pixel/animation decoding is covered by separate renderer gates.', 'No physical Android file-picker or two-phone session was available for this host test.']
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(args.report)


if __name__ == '__main__':
    main()
