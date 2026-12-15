#!/usr/bin/env python3
"""Seal 1.8.30 after source-bound pointer/map checks and package verification."""
import argparse, datetime, importlib.util, json, zipfile
from pathlib import Path
from release173 import *

REQUIRED = {'native-reuse173.json', 'android-package173.json', 'signed-package173.json',
            'pointer-dispatch173.json', 'hero-pages173.json'}
DIAGNOSTICS = {'validation/hero-repeat173/diagnostic.json'}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-source', type=Path, required=True)
    p.add_argument('--apk', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--required-report', action='append', default=[])
    args = p.parse_args()
    old, base_manifest = baseline(args.baseline_source)
    files = source_files(old)
    changes = check_changes(files, old)
    compatibility(lambda n: (ROOT / n).read_bytes())
    source_hashes = {n: v['sha256'] for n, v in files.items()}
    source_hashes.update({'native-engine/' + n: v for n, v in base_manifest['preparedEngineSources'].items()})
    baseline_hashes = {n: v['sha256'] for n, v in old.items()}
    baseline_hashes.update({'native-engine/' + n: v for n, v in base_manifest['preparedEngineSources'].items()})
    report_hashes, reports = {}, {}
    for name in sorted(REQUIRED | set(args.required_report)):
        assert name.endswith('173.json') and '/' not in name
        name = 'validation/' + name
        report = json.loads((ROOT / name).read_text())
        assert report.get('passed', report.get('validationPassed')) is True, 'Failed report: ' + name
        check_bindings(report, source_hashes, baseline_hashes)
        report_hashes[name] = files[name]['sha256']
        reports[name] = report
    diagnostic_hashes = {}
    for name in DIAGNOSTICS:
        diagnostic = json.loads((ROOT / name).read_text())
        check_bindings(diagnostic, source_hashes, baseline_hashes)
        assert diagnostic['purchaseChecksPassed'] and not diagnostic['noChildLeakProven']
        for version, case in diagnostic['runs'].items():
            assert sha(ROOT / 'validation/hero-repeat173' / (version + '.log')) == case['logSha256']
        diagnostic_hashes[name] = files[name]['sha256']
    native = reports['validation/native-reuse173.json']
    package = reports['validation/android-package173.json']
    signed = reports['validation/signed-package173.json']
    for run in reports['validation/hero-pages173.json']['runs']:
        assert sha(ROOT / 'validation/hero-pages173' / (run['name'] + '.log')) == run['logSha256']
    assert native['libraries'] == base_manifest['nativeLibraries']
    assert native['preparedEngineSources'] == base_manifest['preparedEngineSources']
    assert native['compatibility'] == COMPAT
    assert package['sourceSha256'] == package_inputs(files) and package['inputsStableDuringPackaging']
    assert signed['unsignedApkSha256'] == package['unsignedApkSha256'] and signed['payloadUnchanged']
    assert (signed['version'], signed['versionCode'], signed['certificateSha256']) == (VERSION, CODE, CERT)
    assert signed['apkSha256'] == sha(args.apk) and signed['apkBytes'] == args.apk.stat().st_size
    with zipfile.ZipFile(args.apk) as z:
        payload = archive_inventory(z)
        assert payload == package['unsignedPayload']
        assert {n for n in payload if n.lower().endswith(('.scm', '.scx'))} == {'assets/native/weave.scx'}
        for n, v in native['libraries'].items():
            assert payload['lib/' + n.removeprefix('native-libs/')]['sha256'] == v
    del files['NATIVE-BUILD.json']
    manifest = {'projectName': 'StarDroid', 'version': VERSION, 'versionCode': CODE,
                'buildDate': datetime.datetime.now(datetime.timezone.utc).isoformat(),
                'baseSourceSha256': BASE_SOURCE_SHA, **COMPAT,
                'readableSaveSchemas': {'minimum': 1, 'maximum': COMPAT['saveSchema']},
                'apk': signed, 'nativeLibraries': native['libraries'], 'nativeLibraryMethod': native['method'],
                'validation': report_hashes, 'diagnostics': diagnostic_hashes,
                'preparedEngineSources': base_manifest['preparedEngineSources'],
                'changedFiles': changes, 'removedFiles': [],
                'sources': {n: v['sha256'] for n, v in files.items()},
                'limitations': ['No physical Android touch, graphics, GPU, battery or two-phone radio test.',
                                'Poker acceptance is bounded by validation/hero-pages173.json; no full playthrough is implied.',
                                'Repeated Poker purchases retain unfinished hidden training allocations; retail parity is unverified.',
                                'Native libraries are unchanged from 1.8.29, not rebuilt for this Java-only fix.']}
    (ROOT / 'NATIVE-BUILD.json').write_text(json.dumps(manifest, indent=2) + '\n')
    files['NATIVE-BUILD.json'] = {'bytes': (ROOT / 'NATIVE-BUILD.json').stat().st_size, 'sha256': sha(ROOT / 'NATIVE-BUILD.json')}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for n in sorted(files):
            z.write(ROOT / n, PREFIX + n)
    with zipfile.ZipFile(args.output) as z:
        assert archive_inventory(z, PREFIX) == files
    print(json.dumps({'passed': True, 'files': len(files), 'changedFiles': changes,
                      'sourceZipSha256': sha(args.output), 'apkSha256': sha(args.apk)}))

if __name__ == '__main__':
    main()
