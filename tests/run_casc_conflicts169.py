#!/usr/bin/env python3
"""Production import regression checks using a bounded synthetic CASC API."""
from pathlib import Path
import argparse, hashlib, json, subprocess, tempfile, zipfile

ROOT = Path(__file__).resolve().parents[1]

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--baseline-source', type=Path, help='Exact earlier source ZIP for regression reproduction')
    args = parser.parse_args()
    paths = [ROOT/'native/remastered/casc_import.cpp', ROOT/'native/remastered/casc_import.h',
             ROOT/'tests/casc_conflicts169.cpp', Path(__file__).resolve()]
    bound = {str(p.relative_to(ROOT)): sha(p) for p in paths}
    baseline = None
    with tempfile.TemporaryDirectory(prefix='casc-conflicts169-') as temporary:
        work = Path(temporary)
        def compile(source, executable, includes):
            subprocess.run(['g++', '-std=c++17', '-O2', '-Wall', '-Wextra', '-I'+str(ROOT/'third_party/casclib/src'),
                            '-I'+str(includes), str(source), str(paths[2]), '-o', str(executable)], check=True)
        if args.baseline_source:
            before = work/'baseline'; before.mkdir()
            with zipfile.ZipFile(args.baseline_source) as archive:
                for name in ('casc_import.cpp', 'casc_import.h'):
                    matches = [n for n in archive.namelist() if n.endswith('/native/remastered/'+name)]
                    assert len(matches) == 1, matches
                    (before/name).write_bytes(archive.read(matches[0]))
            tool = before/'check'; compile(before/'casc_import.cpp', tool, before)
            old = subprocess.run([str(tool), str(before/'run'), '--probe'], text=True, capture_output=True)
            assert old.returncode == 4 and 'conflicting classic paths' in old.stdout, old.stdout+old.stderr
            baseline = {'sourceZipSha256': sha(args.baseline_source), 'importerSha256': sha(before/'casc_import.cpp'),
                        'exitCode': old.returncode, 'reproducedFailure': old.stdout.strip()}
        tool = work/'check'; compile(paths[0], tool, paths[0].parent)
        run = subprocess.run([str(tool), str(work/'run')], text=True, capture_output=True, check=True)
        results = json.loads(run.stdout)
    assert bound == {str(p.relative_to(ROOT)): sha(p) for p in paths}, 'Sources changed during validation'
    report = {'passed': results['passed'], 'build': 169, 'results': results, 'baseline': baseline, 'sourceSha256': bound,
              'coverage': ['all six shared/SD/locale precedence orders', 'installed language fallback', 'Classic stars',
                           'proven identical content and encoding aliases', 'conflicting payload, length, and unknown-identity rejection',
                           'strict CASC reads', 'traversal rejection', 'cancellation', 'localized SD movies'],
              'limits': ['Synthetic CASC records exercise the production importer, not real archive decompression.',
                         'The reported user RAR was not provided; its exact conflicting path is unknown.',
                         'No physical Android import was run.']}
    (ROOT/'validation/casc-conflicts169.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps(report, indent=2))

if __name__ == '__main__':
    main()
