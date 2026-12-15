#!/usr/bin/env python3
"""Run real offline CASC import with its optional Carbot files unavailable."""
import argparse
import datetime
import hashlib
import json
import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--installation', type=Path, required=True)
    p.add_argument('--complete', type=Path, required=True)
    p.add_argument('--work', type=Path, required=True)
    p.add_argument('--report', type=Path, default=ROOT / 'validation/carbot-casc141.json')
    a = p.parse_args()
    work = a.work.resolve()
    work.mkdir(parents=True, exist_ok=True)
    if any(work.iterdir()):
        raise SystemExit('--work must be empty')
    vendor = ROOT / 'third_party/casclib'
    build = json.loads((vendor / 'BUILD.json').read_text())
    source = [ROOT / 'native/remastered/casc_import.cpp', ROOT / 'native/remastered/casc_import.h',
              ROOT / 'tests/remastered_casc_import126.cpp', ROOT / 'tests/carbot_casc_optional141.cpp',
              Path(__file__).resolve(), vendor / 'BUILD.json']
    source += [vendor / name for name in build['sources']]
    before = {str(f.relative_to(ROOT)): sha(f) for f in source}
    tool = work / 'test-import'
    cmd = ['g++', '-std=c++17', '-O2', '-I' + str(vendor / 'src')]
    cmd += ['-D' + x for x in build['defines']]
    cmd += [str(vendor / x) for x in build['sources']]
    cmd += [str(ROOT / 'native/remastered/casc_import.cpp'), str(ROOT / 'tests/remastered_casc_import126.cpp'),
            str(ROOT / 'tests/carbot_casc_optional141.cpp'), '-Wl,--wrap=CascFindFirstFile',
            '-Wl,--wrap=CascFindNextFile', '-lz', '-o', str(tool)]
    subprocess.run(cmd, check=True)
    output = work / 'without-carbot'
    env = dict(os.environ, STARDROID_TEST_HIDE_CARBOT='1')
    result = subprocess.run([str(tool), str(a.installation.resolve()), str(output)], env=env, capture_output=True, text=True, timeout=600)
    (work / 'import.log').write_text(result.stdout + result.stderr)
    assert result.returncode == 0 and 'success=1' in result.stdout, result.stdout + result.stderr
    actual = {f.relative_to(output).as_posix(): f for f in output.rglob('*') if f.is_file()}
    expected = {f.relative_to(a.complete).as_posix(): f for f in a.complete.rglob('*') if f.is_file()
                and not f.relative_to(a.complete).as_posix().startswith(('carbot/', 'hd2/carbot/', 'hd2/anim/carbot/', 'anim/carbot/'))}
    assert actual.keys() == expected.keys(), (actual.keys() - expected.keys(), expected.keys() - actual.keys())
    assert all(sha(actual[name]) == sha(expected[name]) for name in actual), 'Normal files differ when optional Carbot is unavailable'
    assert before == {str(f.relative_to(ROOT)): sha(f) for f in source}, 'Importer source changed during test'
    report = {'passed': True, 'build': 141, 'createdUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
              'scope': 'Real offline CASC importer with all optional Carbot catalog entries fault-injected as unavailable; verifies complete normal Remastered and Classic outputs are unchanged.',
              'normalFiles': len(actual), 'normalBytes': sum(f.stat().st_size for f in actual.values()),
              'nativeResult': result.stdout.strip(), 'sourceSha256': before,
              'limitations': ['Host-only optional-download fault injection; no Android storage-provider UI or real partial Battle.net download was available.']}
    a.report.parent.mkdir(parents=True, exist_ok=True)
    a.report.write_text(json.dumps(report, indent=2) + '\n')
    print(a.report)


if __name__ == '__main__':
    main()
