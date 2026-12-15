#!/usr/bin/env python3
"""Validate ZIP transactions and all filenames from a private CASC generation.

No user assets are copied into fixtures: all entries contain a synthetic marker.
"""
from pathlib import Path
import argparse, hashlib, json, shutil, subprocess
ROOT = Path(__file__).resolve().parents[1]
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    p = argparse.ArgumentParser()
    p.add_argument('--java-home', type=Path, required=True)
    p.add_argument('--asset-root', type=Path, required=True)
    args = p.parse_args()
    names = ['app/src/main/java/org/openbw/androidtest/' + n + '.java'
             for n in ('Hd2SpritePack', 'RemasteredPack', 'ZipImportBounds')]
    names += ['tests/RemasteredImport126Test.java', 'tests/RemasteredImport127Test.java', 'tests/run_remastered_import127.py']
    before = {n: sha(ROOT / n) for n in names}
    out = ROOT / 'build-native/remastered-import127'
    if out.exists(): shutil.rmtree(out)
    classes = out / 'classes'; classes.mkdir(parents=True)
    corpus = sorted(str(f.relative_to(args.asset_root)) for f in args.asset_root.rglob('*') if f.is_file())
    assert corpus and 'main_000.anim' in corpus, 'Choose the normalized private generation'
    paths = out / 'asset-paths.txt'; paths.write_text('\n'.join(corpus) + '\n')
    log = ''
    commands = [
        [args.java_home / 'bin/javac', '--release', '8', '-encoding', 'UTF-8', '-d', classes,
         *[ROOT / n for n in names if n.endswith('.java')]],
        [args.java_home / 'bin/java', '-Xmx256m', '-cp', classes,
         'org.openbw.androidtest.RemasteredImport127Test', out / 'fixtures', paths],
    ]
    for command in commands:
        result = subprocess.run(list(map(str, command)), capture_output=True, text=True, timeout=180)
        log += result.stdout + result.stderr; (out / 'run.log').write_text(log)
        if result.returncode: raise RuntimeError(log[-12000:])
    result = json.loads([line[7:] for line in log.splitlines() if line.startswith('RESULT ')][-1])
    assert result['passed'] and before == {n: sha(ROOT / n) for n in names}, 'Sources changed during verification'
    report = {**result, 'sourceSha256': before, 'assetPathListSha256': sha(paths),
              'testCases': [line[5:] for line in log.splitlines() if line.startswith('PASS ')],
              'scope': 'Production Java ZIP import using synthetic contents under every actual CASC output filename; expanded presentation/font/locale/foliage whitelist, uppercase/nesting normalization, traversal and alias rejection, existing1.6.0 generation compatibility, all prior transaction and ZIP64 regressions. Private artwork is not bundled; physical Android providers and UI are not tested.'}
    (ROOT / 'validation/remastered-import127.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(result))
if __name__ == '__main__': main()
