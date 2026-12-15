#!/usr/bin/env python3
"""Validate release 1.8.20 inputs and create the distributable source archive."""
from pathlib import Path
import argparse, base64, datetime, hashlib, json, re, zipfile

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
    paths=[args.base_source.resolve(),args.apk.resolve(),args.output.resolve()]
    assert len(set(paths))==3,'Release inputs and output must be distinct'
    checksums=args.output.parent.resolve()/'SHA256SUMS.txt'
    assert args.output.parent.resolve()!=args.base_source.parent.resolve(),'Do not overwrite baseline deliverables or checksums'
    assert checksums not in paths,'Checksum output conflicts with a release input'
    assert sha(args.base_source) == '2270e524a6538cf100e74ee63e8cd13f76297e9bb4f54d281b6eabd65502d401', 'Unexpected baseline source archive'
    with zipfile.ZipFile(args.base_source) as archive:
        prefix = archive.namelist()[0].split('/', 1)[0] + '/'
        old = {n[len(prefix):] for n in archive.namelist() if not n.endswith('/')}
        # Preserve the existing authored import fixtures, never caller game data.
        provenance = json.loads(archive.read(prefix + 'tests/fixtures/content128/provenance.json'))
        fixture_mpqs = {entry['path']: entry['sha256'] for entry in provenance['files']
                        if entry['path'].lower().endswith('.mpq')}
        for name, digest in fixture_mpqs.items():
            assert hashlib.sha256(archive.read(prefix + name)).hexdigest() == digest
        baseline_manifest=json.loads(archive.read(prefix + 'NATIVE-BUILD.json'))
        baseline_prepared=baseline_manifest['preparedEngineSources']
        baseline_certificate=baseline_manifest['apk']['certificateSha256']
        old_app = {n for n in old if n.startswith('app/')}
        new_app = {str(p.relative_to(ROOT)) for p in (ROOT / 'app').rglob('*') if p.is_file()}
        app_prefix = 'app/src/main/java/org/openbw/androidtest/'
        allowed_new_app = {app_prefix+'MapImportView162.java'}
        assert new_app - old_app == allowed_new_app, 'Unexpected app inventory additions'
        assert old_app <= new_app, 'Removed app sources'
        changed_app = sorted(n for n in old_app if hashlib.sha256(archive.read(prefix + n)).hexdigest() != sha(ROOT / n))
        allowed_app = {'app/build.gradle','app/src/main/assets/native/ui-languages.tsv'} | {app_prefix+n+'.java' for n in
            ('NativeSurface','NativeResults','MainActivity','NativeBridge','FpsOverlay161','NativeMaps','MapImportState','ClassicImages140')}
        assert set(changed_app) <= allowed_app, 'Unexpected app changes: ' + repr(changed_app)
        allowed_native = {'native/runtime.cpp','native/gpu_renderer.cpp','native/gpu_renderer.h','native/remastered/gpu_scene.h','native/remastered/terrain.h'}
        rebuilt_libraries={'native-libs/'+abi+'/'+name for abi in ('arm64-v8a','x86_64')
                           for name in ('libopenbw.so','libsmacker.so','libstardroid_archive.so')}
        assert {n for n in old if n.startswith('native-libs/') and n.endswith('.so')}==rebuilt_libraries
        assert {str(p.relative_to(ROOT)) for p in (ROOT/'native-libs').rglob('*.so')}==rebuilt_libraries,'Unexpected rebuilt library inventory'
        # All six libraries are rebuilt from source. Smacker embeds __FILE__,
        # so its bytes depend on the checkout path even with unchanged source.
        # Source, build receipt and signed payload checks below still bind them.
        for name in old:
            if name not in allowed_native and (name.startswith(('native/','vendor/','third_party/')) or (name.startswith('native-libs/') and name not in rebuilt_libraries)):
                assert hashlib.sha256(archive.read(prefix + name)).hexdigest() == sha(ROOT / name), 'Unrelated native input changed: '+name
            if name.startswith('patches/'):
                assert hashlib.sha256(archive.read(prefix+name)).hexdigest()==sha(ROOT/name), 'Historical patch changed: '+name
            if name!='scripts/prepare_native.py' and name.startswith(('tests/','scripts/','validation/','docs/')):
                assert hashlib.sha256(archive.read(prefix+name)).hexdigest()==sha(ROOT/name), 'Historical evidence or build input changed: '+name
        allowed_new_native = {'native/remastered/star_occlusion162.h'}
        assert {str(p.relative_to(ROOT)) for p in (ROOT/'native').rglob('*') if p.is_file()} - old == allowed_new_native, 'Unexpected new native sources'
        new_patches = {str(p.relative_to(ROOT)) for p in (ROOT/'patches').glob('*.patch')} - old
        assert new_patches=={'patches/native-stars162.patch'}, 'Unexpected gameplay patch inventory'

    native = json.loads((ROOT / 'validation/android-build162.json').read_text())
    reconstruction = json.loads((ROOT / 'validation/source-reproduction162.json').read_text())
    assert native['passed'] and reconstruction['passed']
    prepared = reconstruction['preparedEngineSources']
    assert set(prepared) == set(baseline_prepared), 'Unexpected prepared engine inventory change'
    allowed_engine = {'ui/ui.h'}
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
    required = {'android-build162.json','android-package162.json','source-reproduction162.json','signed-package162.json',
                'results-ui162.json','map-import162.json','render-optimizations162.json','render-options162.json',
                'fps162.json','replay-options162.json','replay-options-render162.json','stars162.json',
                'replay-controls162.json','java-ui162.json','protocol162.json','import-generation162.json',
                'composition162.json','space-mission162.json'}
    present = {p.name for p in (ROOT / 'validation').glob('*162.json')}
    assert required <= present, 'Missing reports: ' + repr(required - present)
    for path in sorted((ROOT / 'validation').glob('*162.json')):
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
    protocol=json.loads((ROOT/'validation/protocol162.json').read_text())
    assert protocol['acceptedNearby']==protocol['acceptedRoom']==161,'Unchanged simulation must retain matching161 peers'
    maps=json.loads((ROOT/'validation/map-import162.json').read_text())['results']
    assert maps['baseline']['reproducedHiddenImports']==31,'Missing original import visibility reproduction'
    assert maps['candidate']['validMapsInReported32Case']==31 and maps['candidate']['largestNativeValidatedPack']>=64,'Missing real archive import coverage'
    assert maps['retained2048']['passed'] and maps['retainedCatalog']['bulkMaps']>=2105,'Missing large collection coverage'
    options=json.loads((ROOT/'validation/render-options162.json').read_text())['result']
    assert options['passed'] and options['simulationCommands']==0 and options['widths']>=3,'Experimental renderer controls alter game state or lack layout checks'
    stars=json.loads((ROOT/'validation/stars162.json').read_text())['result']
    assert stars['passed'] and stars['cameras']>=4 and stars['oracle']=='per-HD-sample independent coverage','Missing independent star coverage oracle'
    replay_render=json.loads((ROOT/'validation/replay-options-render162.json').read_text())['results']['fixed']
    assert replay_render['passed'] and replay_render['cases']>=7 and replay_render['checks']>=150,'Missing actual-art replay popup checks'
    renderer=json.loads((ROOT/'validation/render-optimizations162.json').read_text())
    assert renderer['baselinePixelCases']>=86 and renderer['defaultExact'] and renderer['fullResolutionExact'],'Renderer differs from baseline at full resolution'
    assert all(renderer['results'][mode]['passed'] for mode in ('baseline-off','candidate-off','candidate-on')),'Renderer comparison mode failed'
    composition=json.loads((ROOT/'validation/composition162.json').read_text())['result']
    assert composition['passed'] and composition['cases']>=40 and composition['opaqueOverlayExactBetweenDensities'],'Adaptive target changed the HUD composition'
    mission=json.loads((ROOT/'validation/space-mission162.json').read_text())
    assert mission['defaultRasterMatches161'] and mission['fullResolutionExperimentalExact'] and mission['simulationUnchanged'],'Mission rendering/simulation regression'
    results=json.loads((ROOT/'validation/results-ui162.json').read_text())['results']
    assert results['before']['violations']>0 and results['fixed']['violations']==0 and results['fixed']['cases']>=42,'Results screenshot regressions were not reproduced and resolved'
    # Gameplay, save and recorded-replay implementations are preserved byte for
    # byte above; the only prepared-engine edit is a GPU-only terrain prepass.
    assert re.search(r'\bENGINE\s*=\s*161\s*;', (ROOT/'native/replay.h').read_text())
    package = json.loads((ROOT / 'build-native/offline-apk/package-report.json').read_text())
    packaging = json.loads((ROOT/'validation/android-package162.json').read_text())
    assert packaging['packageReportSha256'] == sha(ROOT/'build-native/offline-apk/package-report.json')
    assert packaging['unsignedApkSha256'] == package['apkSha256'] and packaging['inputsStableDuringPackaging']
    signed = json.loads((ROOT / 'validation/signed-package162.json').read_text())
    assert package['versionName'] == '1.8.20' and package['versionCode'] == 162
    assert package['applicationId']=='org.openbw.androidtest','Application identity changed'
    assert signed['apkSha256'] == sha(args.apk)
    assert signed['passed'] and signed['version']=='1.8.20' and signed['versionCode']==162,'Incorrect signed release version'
    assert signed['certificateSha256']==baseline_certificate,'Signing certificate changed'
    assert signed['bytes']==args.apk.stat().st_size,'Signed size mismatch'
    assert signed['zipAlignment16KB'] and signed['elfLoadSegmentAlignment16KB'] and signed['packagedNativeBytesMatch'],'Invalid native package alignment or content'
    verification=signed['signatureVerification']
    assert 'Verifies' in verification and 'Number of signers: 1' in verification,'Signature verification failed'
    for scheme in (2,3):
        assert f'Verified using v{scheme} scheme (APK Signature Scheme v{scheme}): true' in verification,'Required APK signature scheme missing'
    assert 'Signer #1 certificate SHA-256 digest: '+baseline_certificate in verification,'Verified certificate mismatch'
    current_java = {str(p.relative_to(ROOT)) for p in (ROOT/'app/src/main/java').rglob('*.java')}
    assert set(package['javaSources']) == current_java, 'Incomplete or stale packaged Java inventory'
    for name, digest in package['javaSources'].items():
        assert sha(ROOT / name) == digest, 'Stale Java build: ' + name
    with zipfile.ZipFile(args.apk) as archive:
        names=archive.namelist()
        payload=packaging['unsignedPayload']
        signed_names=set(names)
        assert len(names)==len(signed_names),'Duplicate signed APK entry'
        assert set(payload)<=signed_names,'Signed APK removed unsigned payload'
        added=signed_names-set(payload)
        expected_signing={'META-INF/MANIFEST.MF','META-INF/OPENBW-T.RSA','META-INF/OPENBW-T.SF'}
        assert added in (set(),expected_signing),'Unexpected signed APK additions'
        signing_entries={name:{'sha256':hashlib.sha256(archive.read(name)).hexdigest(),
                              'bytes':archive.getinfo(name).file_size} for name in sorted(added)}
        for name,record in payload.items():
            assert archive.getinfo(name).file_size==record['bytes'] and hashlib.sha256(archive.read(name)).hexdigest()==record['sha256'],'Signed payload changed: '+name
        if added:
            # These are signing metadata, not app payload. Bind them too, and
            # require the JAR manifest to describe every original payload byte.
            raw_manifest=archive.read('META-INF/MANIFEST.MF')
            sections=raw_manifest.decode('utf-8').replace('\r\n','\n').replace('\n ','').strip().split('\n\n')
            manifest_payload={}
            for section in sections[1:]:
                fields={}
                for line in section.splitlines():
                    key,value=line.split(': ',1)
                    assert key not in fields,'Duplicate signing manifest field'
                    fields[key]=value
                name=fields['Name']
                assert name not in manifest_payload,'Duplicate signing manifest entry'
                manifest_payload[name]=base64.b64decode(fields['SHA-256-Digest'],validate=True).hex()
            assert set(manifest_payload)==set(payload),'Signing manifest payload inventory changed'
            assert all(digest==payload[name]['sha256'] for name,digest in manifest_payload.items()),'Signing manifest payload digest mismatch'
            assert all(record['bytes']>0 for record in signing_entries.values()),'Empty APK signing metadata'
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
    source.update(('BUILD-1.8.20.txt', 'VALIDATION.md'))
    source.discard('NATIVE-BUILD.json')
    source = {n for n in source if (ROOT / n).is_file() and '__pycache__' not in Path(n).parts
              and not n.endswith(('.pyc', '.orig', '.rej'))}
    assert old - {'NATIVE-BUILD.json'} <= source, 'Historical source inventory was removed'
    for name in source:
        path = Path(name)
        assert not (ROOT/path).is_symlink() and (ROOT/path).resolve().is_relative_to(ROOT.resolve()), 'External or symlinked archive input: '+name
        assert not any(part in ('.tools', 'build-native', 'dist', 'signing', 'signing-private', 'private-data161') for part in path.parts)
        assert path.suffix.lower() not in ('.p12', '.pfx', '.pkcs12', '.jks', '.keystore', '.key')
        if path.suffix.lower() == '.mpq':
            assert name in fixture_mpqs and sha(ROOT / name) == fixture_mpqs[name], 'Unexpected game archive: ' + name
    manifest = {
        'projectName': 'StarDroid', 'version': '1.8.20', 'versionCode': 162,
        'status': 'Signed Android build', 'buildDate': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'ndk': 'r27d', 'api': 26, 'targetApi': 35, 'nativeEngineRebuilt': True,
        'nativeEngineVersion': 'StarDroid-1.8.20', 'nativeSimulationVersion': 161,
        'nearbyProtocolBuild': 161, 'multiplayerProtocolBuild': 161, 'saveSchema': 25, 'readableSaveSchemas': {'minimum': 1, 'maximum': 25},
        'baseSourceSha256': sha(args.base_source), 'applicationChangesFrom1819': changed_app, 'newApplicationSources': sorted(allowed_new_app), 'preparedEngineChanges': sorted(changed_engine),
        'nativeChanges': 'Optional default-off GPU rendering test: terrain/star/copy elision and batching, and lower battlefield density at wide zoom. No simulation, AI, save or replay rules changed. Results/replay menus, observer results presentation, map import visibility/reporting, and physical-screen FPS positioning corrected. Multiplayer retains161 and saves retain schema25.',
        'apk': signed, 'apkSigningEntries': signing_entries, 'nativeLibraries': native['libraries'], 'validation': reports,
        'nativeReconstructionReceipt': 'validation/source-reproduction162.json',
        'androidBuildReceipt': 'validation/android-build162.json',
        'preparedEngineSources': reconstruction['preparedEngineSources'],
        'sources': {n: sha(ROOT / n) for n in sorted(source)},
        'limitations': ['No physical Android or live wireless multiplayer test',
                        'No full retail campaign playthrough', 'Offline packaging; Android lint not run',
                        'Replay/results UI uses original Classic assets and representative authored-extent HD fixtures, not the reporter exact imported HD pack',
                        'The user map ZIP was not supplied; import regressions use generated archives',
                        'GPU tests use host EGL and controlled fixtures; no phone FPS or exact retail HD-art performance claim']}
    (ROOT / 'NATIVE-BUILD.json').write_text(json.dumps(manifest, indent=2) + '\n')
    manifest_digest = sha(ROOT/'NATIVE-BUILD.json')
    source.add('NATIVE-BUILD.json')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for name in sorted(source):
            archive.write(ROOT / name, 'StarDroid-1.8.20/' + name)
    with zipfile.ZipFile(args.output) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(source)
        for name,digest in {**manifest['sources'],'NATIVE-BUILD.json':manifest_digest}.items():
            assert hashlib.sha256(archive.read('StarDroid-1.8.20/'+name)).hexdigest() == digest, 'Archive changed during creation: '+name
    (args.output.parent / 'SHA256SUMS.txt').write_text('\n'.join(
        sha(p) + '  ' + p.name for p in (args.apk, args.output)) + '\n')
    print(json.dumps({'passed': True, 'sourceFiles': len(source), 'reports': len(reports),
                      'apkSha256': sha(args.apk), 'sourceSha256': sha(args.output)}))

if __name__ == '__main__':
    main()
