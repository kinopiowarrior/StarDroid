#!/usr/bin/env python3
"""Validate release 1.8.17 inputs and create the distributable source archive."""
from pathlib import Path
import argparse, datetime, hashlib, json, zipfile

ROOT = Path(__file__).resolve().parents[1]
def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def check_source_bindings(value, report_name):
    """Also validate compiler dependency receipts nested inside test reports.

    Baseline copies and private fixtures live in build-native and are deliberately
    outside the distributable production tree. Their own runners validate them.
    """
    if isinstance(value, list):
        for item in value:
            check_source_bindings(item, report_name)
    elif isinstance(value, dict):
        for name, item in value.items():
            if name.lower().startswith('baseline'):
                # Historical source maps describe the genuine comparison build,
                # not the candidate. Each runner binds their archive separately.
                continue
            if isinstance(item, str) and len(item) == 64 and all(c in '0123456789abcdef' for c in item):
                path = Path(name)
                if not path.is_absolute():
                    path = ROOT / path
                try:
                    relative = path.resolve().relative_to(ROOT.resolve())
                except ValueError:
                    continue
                if relative.parts and relative.parts[0] in ('app', 'native', 'native-engine', 'patches', 'vendor', 'third_party', 'scripts', 'tests'):
                    assert path.is_file(), 'Missing bound source in ' + report_name + ': ' + name
                    assert sha(path) == item, 'Stale nested source binding in ' + report_name + ': ' + name
            elif isinstance(item, (dict, list)):
                check_source_bindings(item, report_name)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('base-source', 'apk', 'output'):
        parser.add_argument('--' + name, type=Path, required=True)
    args = parser.parse_args()
    with zipfile.ZipFile(args.base_source) as archive:
        prefix = archive.namelist()[0].split('/', 1)[0] + '/'
        old = {n[len(prefix):] for n in archive.namelist() if not n.endswith('/')}
        # Preserve the existing authored import fixtures, never caller game data.
        provenance = json.loads(archive.read(prefix + 'tests/fixtures/content128/provenance.json'))
        fixture_mpqs = {entry['path']: entry['sha256'] for entry in provenance['files']
                        if entry['path'].lower().endswith('.mpq')}
        for name, digest in fixture_mpqs.items():
            assert hashlib.sha256(archive.read(prefix + name)).hexdigest() == digest
        baseline_prepared = json.loads(archive.read(prefix + 'NATIVE-BUILD.json'))['preparedEngineSources']
        old_app = {n for n in old if n.startswith('app/')}
        new_app = {str(p.relative_to(ROOT)) for p in (ROOT / 'app').rglob('*') if p.is_file()}
        app_prefix = 'app/src/main/java/org/openbw/androidtest/'
        allowed_new_app = {app_prefix + n + '.java' for n in ('ObserverStats159','Diagnostics159')}
        assert new_app - old_app == allowed_new_app, 'Unexpected app inventory additions'
        assert old_app <= new_app, 'Removed app sources'
        changed_app = sorted(n for n in old_app if hashlib.sha256(archive.read(prefix + n)).hexdigest() != sha(ROOT / n))
        allowed_app = {'app/build.gradle'} | {app_prefix+n+'.java' for n in
            ('NativeBridge','NativeSurface','NativeHud','NativeResults','MatchSetup','MatchOutcome','NearbyProtocol','RoomProtocol','AppDiagnostics','MainActivity')}
        assert set(changed_app) <= allowed_app, 'Unexpected app changes: ' + repr(changed_app)
        allowed_native = {'native/'+n for n in ('runtime.cpp','multiplayer.h','save_state.h','replay.h','remastered/runtime.h','generated/wasm_main.cpp')}
        for name in old:
            if name not in allowed_native and (name.startswith(('native/','vendor/','third_party/')) or (name.startswith('native-libs/') and not name.endswith('/libopenbw.so'))):
                assert hashlib.sha256(archive.read(prefix + name)).hexdigest() == sha(ROOT / name), 'Unrelated native input changed: '+name
            if name.startswith('patches/'):
                assert hashlib.sha256(archive.read(prefix+name)).hexdigest()==sha(ROOT/name), 'Historical patch changed: '+name
        allowed_new_native = {'native/'+n for n in ('observer159.h','observer_stats159.h','diagnostics159.h','diagnostics_game159.h','diagnostics_observer159.h','replay_format159.h')}
        assert {str(p.relative_to(ROOT)) for p in (ROOT/'native').rglob('*') if p.is_file()} - old == allowed_new_native, 'Unexpected new native sources'
        new_patches = {str(p.relative_to(ROOT)) for p in (ROOT/'patches').glob('*.patch')} - old
        assert new_patches == {'patches/native-'+n+'159.patch' for n in ('core','observer','async','replays')}, 'Unexpected patch additions'

    native = json.loads((ROOT / 'validation/android-build159.json').read_text())
    reconstruction = json.loads((ROOT / 'validation/source-reproduction159.json').read_text())
    assert native['passed'] and reconstruction['passed']
    prepared = reconstruction['preparedEngineSources']
    assert set(prepared) == set(baseline_prepared), 'Unexpected prepared engine inventory change'
    allowed_engine = {'bwgame.h','actions.h','data_loading.h','game_types.h','data_types.h','replay.h',
        'web/sandbox.h','web/wasm_main.cpp','web/campaign_ai.h','web/campaign_transports117.h','ui/ui.h'}
    changed_engine = {n for n in baseline_prepared if prepared[n] != baseline_prepared[n]}
    assert changed_engine <= allowed_engine, 'Unexpected prepared engine changes: '+repr(changed_engine-allowed_engine)
    for name, digest in native['sourceSha256'].items():
        assert sha(ROOT / name) == digest, 'Stale native build: ' + name
    for name, digest in native['libraries'].items():
        assert sha(ROOT / name) == digest, 'Changed native binary: ' + name
    for name, digest in reconstruction['preparedEngineSources'].items():
        assert sha(ROOT / 'native-engine' / name) == digest, 'Stale prepared tree: ' + name
    for name, digest in reconstruction['preparationInputSha256'].items():
        assert sha(ROOT / name) == digest, 'Stale reproduction input: ' + name

    reports = {}
    required = {'android-build159.json','android-package159.json','source-reproduction159.json','signed-package159.json',
                'core159.json','async159.json','observer159.json','observer-stats159.json',
                'observer-ui159.json','diagnostics159.json','diagnostics-hooks159.json','replay159.json','protocol159.json','retained159.json'}
    present = {p.name for p in (ROOT / 'validation').glob('*159.json')}
    assert required <= present, 'Missing reports: ' + repr(required - present)
    for path in sorted((ROOT / 'validation').glob('*159.json')):
        report = json.loads(path.read_text())
        assert report.get('passed') is True, 'Failed report: ' + path.name
        check_source_bindings(report, path.name)
        for key in ('sourceSha256', 'sources', 'sha256', 'preparationInputSha256'):
            values = report.get(key)
            if isinstance(values, dict):
                for name, digest in values.items():
                    if isinstance(digest, str) and len(digest) == 64 and (ROOT / name).is_file():
                        assert sha(ROOT / name) == digest, 'Stale report ' + path.name + ': ' + name
        reports[str(path.relative_to(ROOT))] = sha(path)
    retained = json.loads((ROOT/'validation/retained159.json').read_text())
    for name, record in retained['reports'].items():
        assert Path(name).name == name, 'Invalid retained report path'
        assert sha(ROOT/'validation'/name) == record['sha256'], 'Changed retained report: '+name
    assert json.loads((ROOT/'validation/diagnostics159.json').read_text())['engineTested'], 'Missing diagnostics simulation/render test'
    assert json.loads((ROOT/'validation/replay159.json').read_text())['commandReferenceAudit']['passed'], 'Missing replay command reference audit'
    package = json.loads((ROOT / 'build-native/offline-apk/package-report.json').read_text())
    packaging = json.loads((ROOT/'validation/android-package159.json').read_text())
    assert packaging['packageReportSha256'] == sha(ROOT/'build-native/offline-apk/package-report.json')
    assert packaging['unsignedApkSha256'] == package['apkSha256'] and packaging['inputsStableDuringPackaging']
    signed = json.loads((ROOT / 'validation/signed-package159.json').read_text())
    assert package['versionName'] == '1.8.17' and package['versionCode'] == 159
    assert signed['apkSha256'] == sha(args.apk)
    current_java = {str(p.relative_to(ROOT)) for p in (ROOT/'app/src/main/java').rglob('*.java')}
    assert set(package['javaSources']) == current_java, 'Incomplete or stale packaged Java inventory'
    for name, digest in package['javaSources'].items():
        assert sha(ROOT / name) == digest, 'Stale Java build: ' + name
    with zipfile.ZipFile(args.apk) as archive:
        for entry in package['entries']:
            assert hashlib.sha256(archive.read(entry['name'])).hexdigest() == entry['sha256']
        apk_libraries = {name for name in archive.namelist() if name.startswith('lib/') and name.endswith('.so')}
        expected_libraries = {'lib/'+name.removeprefix('native-libs/'): digest for name,digest in native['libraries'].items()}
        assert apk_libraries == set(expected_libraries), 'Packaged native inventory mismatch'
        for name,digest in expected_libraries.items():
            assert hashlib.sha256(archive.read(name)).hexdigest() == digest, 'APK contains a stale native library: '+name

    source = set(old)
    for folder in ('app', 'native', 'patches', 'scripts', 'tests', 'validation', 'docs', 'native-libs'):
        source.update(str(p.relative_to(ROOT)) for p in (ROOT / folder).rglob('*') if p.is_file())
    source.update(('BUILD-1.8.17.txt', 'VALIDATION.md'))
    source.discard('NATIVE-BUILD.json')
    source = {n for n in source if (ROOT / n).is_file() and '__pycache__' not in Path(n).parts
              and not n.endswith(('.pyc', '.orig', '.rej'))}
    for name in source:
        path = Path(name)
        assert not (ROOT/path).is_symlink() and (ROOT/path).resolve().is_relative_to(ROOT.resolve()), 'External or symlinked archive input: '+name
        assert not any(part in ('.tools', 'build-native', 'dist', 'signing', 'signing-private', 'private-data159') for part in path.parts)
        assert path.suffix.lower() not in ('.p12', '.pfx', '.pkcs12', '.jks', '.keystore', '.key')
        if path.suffix.lower() == '.mpq':
            assert name in fixture_mpqs and sha(ROOT / name) == fixture_mpqs[name], 'Unexpected game archive: ' + name
    manifest = {
        'projectName': 'StarDroid', 'version': '1.8.17', 'versionCode': 159,
        'status': 'Signed Android build', 'buildDate': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'ndk': 'r27d', 'api': 26, 'targetApi': 35, 'nativeEngineRebuilt': True,
        'nativeEngineVersion': 'StarDroid-1.8.17', 'nativeSimulationVersion': 159,
        'nearbyProtocolBuild': 159, 'multiplayerProtocolBuild': 159, 'saveSchema': 24, 'readableSaveSchemas': {'minimum': 1, 'maximum': 24},
        'baseSourceSha256': sha(args.base_source), 'applicationChangesFrom1816': changed_app, 'newApplicationSources': sorted(allowed_new_app), 'preparedEngineChanges': sorted(changed_engine),
        'nativeChanges': 'Three engine corrections, bounded asynchronous HD decoding, local non-UMS observers and statistics, optional diagnostics, and bounded Remastered replay import. Simulation/wireless compatibility159; save schema24 retains older save readers.',
        'apk': signed, 'nativeLibraries': native['libraries'], 'validation': reports,
        'nativeReconstructionReceipt': 'validation/source-reproduction159.json',
        'androidBuildReceipt': 'validation/android-build159.json',
        'preparedEngineSources': reconstruction['preparedEngineSources'],
        'sources': {n: sha(ROOT / n) for n in sorted(source)},
        'limitations': ['No physical Android or live wireless multiplayer test',
                        'No full retail campaign playthrough', 'Offline packaging; Android lint not run']}
    (ROOT / 'NATIVE-BUILD.json').write_text(json.dumps(manifest, indent=2) + '\n')
    manifest_digest = sha(ROOT/'NATIVE-BUILD.json')
    source.add('NATIVE-BUILD.json')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for name in sorted(source):
            archive.write(ROOT / name, 'StarDroid-1.8.17/' + name)
    with zipfile.ZipFile(args.output) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(source)
        for name,digest in {**manifest['sources'],'NATIVE-BUILD.json':manifest_digest}.items():
            assert hashlib.sha256(archive.read('StarDroid-1.8.17/'+name)).hexdigest() == digest, 'Archive changed during creation: '+name
    (args.output.parent / 'SHA256SUMS.txt').write_text('\n'.join(
        sha(p) + '  ' + p.name for p in (args.apk, args.output)) + '\n')
    print(json.dumps({'passed': True, 'sourceFiles': len(source), 'reports': len(reports),
                      'apkSha256': sha(args.apk), 'sourceSha256': sha(args.output)}))

if __name__ == '__main__':
    main()
