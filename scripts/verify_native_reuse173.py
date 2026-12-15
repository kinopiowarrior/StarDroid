#!/usr/bin/env python3
"""Verify the unchanged native runtime against the pinned delivered APK/source."""
import argparse, json, zipfile
from pathlib import Path
from release173 import *

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-source', type=Path, required=True)
    p.add_argument('--baseline-apk', type=Path, required=True)
    args = p.parse_args()
    old, manifest = baseline(args.baseline_source)
    assert sha(args.baseline_apk) == BASE_APK_SHA
    native = {n: v['sha256'] for n, v in old.items() if production_native(n)}
    assert native == {n: sha(ROOT / n) for n in native}, 'Native source/recipe/library differs from baseline'
    expected = {'native-libs/' + abi + '/' + lib for abi in ('arm64-v8a', 'x86_64')
                for lib in ('libopenbw.so', 'libsmacker.so', 'libstardroid_archive.so')}
    libraries = {n: native[n] for n in expected}
    assert libraries == manifest['nativeLibraries']
    with zipfile.ZipFile(args.baseline_apk) as z:
        for name, expected_hash in libraries.items():
            assert digest(z.read('lib/' + name.removeprefix('native-libs/'))) == expected_hash
    compatibility(lambda n: (ROOT / n).read_bytes())
    generated = manifest['preparedEngineSources']
    if (ROOT / 'native-engine').exists():
        actual = {p.relative_to(ROOT / 'native-engine').as_posix(): sha(p)
                  for p in (ROOT / 'native-engine').rglob('*') if p.is_file()}
        assert actual == generated, 'Generated native engine differs from baseline'
    report = {'passed': True, 'build': CODE, 'method': 'Reuse byte-identical shipped native libraries; no native rebuild claimed.',
              'baselineVersion': '1.8.29', 'baselineArchiveSha256': BASE_SOURCE_SHA, 'baselineApkSha256': BASE_APK_SHA,
              'sourceSha256': native, 'baselineSourceSha256': native, 'libraries': libraries,
              'preparedEngineSources': generated, 'compatibility': COMPAT,
              'physicalDeviceTested': False}
    (ROOT / 'validation/native-reuse173.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': True, 'nativeInputs': len(native), 'libraries': len(libraries), 'compatibility': COMPAT}))

if __name__ == '__main__':
    main()
