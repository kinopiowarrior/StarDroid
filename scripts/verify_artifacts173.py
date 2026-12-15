#!/usr/bin/env python3
"""Validate final 1.8.30 archives without executing their packaged code."""
import argparse, json, os, subprocess, zipfile
from pathlib import Path
from release173 import *
from seal_release173 import REQUIRED, DIAGNOSTICS

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-source', type=Path, required=True)
    p.add_argument('--source', type=Path, required=True)
    p.add_argument('--apk', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    args = p.parse_args()
    old, base_manifest = baseline(args.baseline_source)
    with zipfile.ZipFile(args.source) as source, zipfile.ZipFile(args.apk) as apk:
        files, payload = archive_inventory(source, PREFIX), archive_inventory(apk)
        read = lambda n: source.read(PREFIX + n)
        load = lambda n: json.loads(read(n))
        manifest = load('NATIVE-BUILD.json')
        assert (manifest['version'], manifest['versionCode']) == (VERSION, CODE)
        assert manifest['baseSourceSha256'] == BASE_SOURCE_SHA
        assert set(files) == set(manifest['sources']) | {'NATIVE-BUILD.json'}
        for n, v in manifest['sources'].items():
            assert files[n]['sha256'] == v
        changes = check_changes(files, old)
        assert changes == manifest['changedFiles'] and manifest['removedFiles'] == []
        assert compatibility(read) == {k: manifest[k] for k in COMPAT}
        assert manifest['nativeLibraries'] == base_manifest['nativeLibraries']
        assert manifest['preparedEngineSources'] == base_manifest['preparedEngineSources']
        hashes = {n: v['sha256'] for n, v in files.items()}
        hashes.update({'native-engine/' + n: v for n, v in manifest['preparedEngineSources'].items()})
        baseline_hashes = {n: v['sha256'] for n, v in old.items()}
        baseline_hashes.update({'native-engine/' + n: v for n, v in base_manifest['preparedEngineSources'].items()})
        assert {'validation/' + n for n in REQUIRED} <= set(manifest['validation'])
        for n, v in manifest['validation'].items():
            assert files[n]['sha256'] == v
            report = load(n)
            assert report.get('passed', report.get('validationPassed')) is True
            check_bindings(report, hashes, baseline_hashes)
        assert set(manifest['diagnostics']) == DIAGNOSTICS
        for n, v in manifest['diagnostics'].items():
            assert files[n]['sha256'] == v
            diagnostic = load(n)
            check_bindings(diagnostic, hashes, baseline_hashes)
            assert diagnostic['purchaseChecksPassed'] and not diagnostic['noChildLeakProven']
            for version, case in diagnostic['runs'].items():
                assert files['validation/hero-repeat173/' + version + '.log']['sha256'] == case['logSha256']
        package, signed = load('validation/android-package173.json'), load('validation/signed-package173.json')
        native = load('validation/native-reuse173.json')
        for run in load('validation/hero-pages173.json')['runs']:
            assert files['validation/hero-pages173/' + run['name'] + '.log']['sha256'] == run['logSha256']
        assert native['libraries'] == manifest['nativeLibraries'] and native['compatibility'] == COMPAT
        assert package['sourceSha256'] == package_inputs(files)
        assert package['inputsStableDuringPackaging'] and signed['payloadUnchanged']
        assert package['unsignedPayload'] == payload
        assert signed['unsignedApkSha256'] == package['unsignedApkSha256']
        assert signed['apkSha256'] == sha(args.apk) and signed['apkBytes'] == args.apk.stat().st_size
        assert signed == manifest['apk'] and signed['certificateSha256'] == CERT
        assert {n for n in payload if n.lower().endswith(('.scm', '.scx'))} == {'assets/native/weave.scx'}
        for n, v in manifest['nativeLibraries'].items():
            assert files[n]['sha256'] == v and payload['lib/' + n.removeprefix('native-libs/')]['sha256'] == v
        assert len(manifest['nativeLibraries']) == 6
    java, bt = ROOT / '.tools/jdk-17.0.21+9', ROOT / '.tools/android-15'
    env = dict(os.environ, JAVA_HOME=str(java), PATH=str(java / 'bin') + os.pathsep + os.environ['PATH'])
    signature = subprocess.check_output([str(bt / 'apksigner'), 'verify', '--verbose', '--print-certs', str(args.apk)], env=env, text=True)
    assert 'certificate SHA-256 digest: ' + CERT in signature
    assert 'Verified using v2 scheme (APK Signature Scheme v2): true' in signature
    assert 'Verified using v3 scheme (APK Signature Scheme v3): true' in signature
    subprocess.run([str(bt / 'zipalign'), '-c', '-P', '16', '4', str(args.apk)], check=True, capture_output=True)
    badging = subprocess.check_output([str(bt / 'aapt'), 'dump', 'badging', str(args.apk)], text=True)
    for value in ("name='org.openbw.androidtest'", "versionCode='173'", "versionName='1.8.30'", "sdkVersion:'26'", "targetSdkVersion:'35'"):
        assert value in badging
    report = {'passed': True, 'build': CODE, 'sourceSha256': sha(args.source), 'apkSha256': sha(args.apk),
              'sourceFiles': len(files), 'apkEntries': len(payload), 'changedFiles': changes,
              'historicalFilesPreserved': sum(n.startswith(('tests/', 'validation/', 'patches/')) for n in old),
              'nativeLibrariesUnchanged': True, 'compatibility': COMPAT,
              'certificateSha256': CERT, 'physicalDeviceTested': False,
              'method': 'Final archive inventories, pinned baseline, receipt bindings, payload and Android signature/alignment verification.'}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report))

if __name__ == '__main__':
    main()
