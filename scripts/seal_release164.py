#!/usr/bin/env python3
"""Validate release 1.8.22 inputs and create the distributable source archive."""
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
    assert sha(args.base_source) == '50de393670c90bee4a2299faf0469f84958d4ac11814e2a272988b544d3efc6c', 'Unexpected baseline source archive'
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
        allowed_new_app = set()
        assert new_app - old_app == allowed_new_app, 'Unexpected app inventory additions'
        assert old_app <= new_app, 'Removed app sources'
        changed_app = sorted(n for n in old_app if hashlib.sha256(archive.read(prefix + n)).hexdigest() != sha(ROOT / n))
        allowed_app = {'app/build.gradle'} | {app_prefix+n+'.java' for n in
            ('NativeSurface','NativeResults','ReplayMenuLayout160','GameLocales149')}
        assert set(changed_app) <= allowed_app, 'Unexpected app changes: ' + repr(changed_app)
        allowed_native = {'native/remastered/terrain.h','native/remastered/gpu_scene.h','native/gpu_renderer.cpp','native/gpu_renderer.h'}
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
            if name.startswith(('tests/','scripts/','validation/','docs/')):
                assert hashlib.sha256(archive.read(prefix+name)).hexdigest()==sha(ROOT/name), 'Historical evidence or build input changed: '+name
        allowed_new_native = set()
        assert {str(p.relative_to(ROOT)) for p in (ROOT/'native').rglob('*') if p.is_file()} - old == allowed_new_native, 'Unexpected new native sources'
        new_patches = {str(p.relative_to(ROOT)) for p in (ROOT/'patches').glob('*.patch')} - old
        assert not new_patches, 'Unexpected patch inventory change'

    native = json.loads((ROOT / 'validation/android-build164.json').read_text())
    reconstruction = json.loads((ROOT / 'validation/source-reproduction164.json').read_text())
    assert native['passed'] and reconstruction['passed']
    prepared = reconstruction['preparedEngineSources']
    assert set(prepared) == set(baseline_prepared), 'Unexpected prepared engine inventory change'
    allowed_engine = set()
    changed_engine = {n for n in baseline_prepared if prepared[n] != baseline_prepared[n]}
    assert changed_engine == allowed_engine, 'Unexpected prepared engine changes: '+repr(changed_engine)
    for name, digest in native['sourceSha256'].items():
        assert sha(ROOT / name) == digest, 'Stale native build: ' + name
    for name, digest in native['libraries'].items():
        assert sha(ROOT / name) == digest, 'Changed native binary: ' + name
    for name, digest in reconstruction['preparedEngineSources'].items():
        assert sha(ROOT / 'native-engine' / name) == digest, 'Stale prepared tree: ' + name
    for name, digest in reconstruction['preparationInputSha256'].items():
        assert sha(ROOT / name) == digest, 'Stale reproduction input: ' + name

    reports = {}
    required = {'android-build164.json','android-package164.json','source-reproduction164.json','signed-package164.json',
                'water164.json','menus164.json','speed-labels164.json',
                'java-ui164.json','protocol164.json','import-generation164.json'}
    present = {p.name for p in (ROOT / 'validation').glob('*164.json')}
    assert required <= present, 'Missing reports: ' + repr(required - present)
    for path in sorted((ROOT / 'validation').glob('*164.json')):
        report = json.loads(path.read_text())
        assert report.get('passed') is True, 'Failed report: ' + path.name
        assert report.get('build', report.get('versionCode')) == 164, 'Wrong report build: ' + path.name
        for key in ('baselineSourceSha256','baselineArchiveSha256'):
            if key in report:
                assert report[key] == sha(args.base_source), 'Wrong comparison baseline in ' + path.name
        check_source_bindings(report, path.name)
        for key in ('sourceSha256', 'sources', 'sha256', 'preparationInputSha256'):
            values = report.get(key)
            if isinstance(values, dict):
                for name, digest in values.items():
                    if isinstance(digest, str) and len(digest) == 64 and (ROOT / name).is_file():
                        assert sha(ROOT / name) == digest, 'Stale report ' + path.name + ': ' + name
        reports[str(path.relative_to(ROOT))] = sha(path)
    protocol=json.loads((ROOT/'validation/protocol164.json').read_text())
    assert protocol['acceptedNearby']==protocol['acceptedRoom']==161,'Unchanged simulation must retain matching 161 peers'
    assert protocol['checks'] >= 70 and protocol['rejectedNearby'] == [160,159,158,151,137] and protocol['rejectedRoom'] == [160,159,158,151,87], 'Protocol regression coverage incomplete'
    imports=json.loads((ROOT/'validation/import-generation164.json').read_text())
    assert imports['requiredExtractionRevision']==1 and imports['sourceUnchangedDuringRun'], 'Import compatibility contract changed'
    assert imports['results']==[{'passed':True,'cases':16},{'passed':True,'checks':18}], 'Import transaction or launch-gate coverage incomplete'
    # Feature evidence must reproduce the reported failures in baseline163 and
    # bind the repaired production implementation, not merely report success.
    water=json.loads((ROOT/'validation/water164.json').read_text())
    menus=json.loads((ROOT/'validation/menus164.json').read_text())
    speed=json.loads((ROOT/'validation/speed-labels164.json').read_text())
    assert all(report['passed'] for report in (water,menus,speed))
    for report, required_sources in ((water,allowed_native),(menus,{app_prefix+n+'.java' for n in ('NativeResults','ReplayMenuLayout160','NativeSurface')}),(speed,{app_prefix+n+'.java' for n in ('GameLocales149','NativeSurface')})):
        assert required_sources <= set(report['sourceSha256']), 'Feature report omits changed production inputs'
    assert water['baselineSourceSha256']==sha(args.base_source) and water['actualWaterWorkReduced'] and water['cacheReuseVerified'], 'Water workload evidence incomplete'
    assert water['unchangedPathsExact'] and water['unsupportedFallbackExact'] and water['maxAllowedWaterChannelDelta']==3, 'Water quality/fallback contract changed'
    assert water['defaultExact'] is False, 'Floating-point water rounding must not be represented as bit-exact'
    water_runs=water['results']
    assert set(water_runs)=={'baseline','candidate','fallback'}, 'Water renderer comparison inventory incomplete'
    for run in water_runs.values():
        assert run['passed'] and run['result']['passed'] and run['result']['realGLES'] and run['result']['contextRecoveryExact'], 'Water GLES/context test failed'
        assert run['result']['cases']>=60, 'Water renderer comparison coverage incomplete'
        assert run['cache'] and all(all(record[key] for key in ('pausedExact','rewindExact','trimExact','terrainReloadExact','sharedCacheBounded','transientPressureExact')) for record in run['cache']), 'Water cache regression coverage incomplete'
    base_water=water_runs['baseline']; gpu_water=water_runs['candidate']
    assert base_water['capturesSha256']==water_runs['fallback']['capturesSha256'], 'Unsupported shader fallback changed baseline output'
    assert set(base_water['capturesSha256'])==set(gpu_water['capturesSha256'])==set(water['baselineComparisons']), 'Water capture inventory differs'
    assert len(water['baselineComparisons'])>=138 and all(record['maxChannelDelta']<=3 for record in water['baselineComparisons'].values()), 'Water capture coverage or rounding allowance failed'
    assert len(base_water['benchmarks'])==len(gpu_water['benchmarks'])>=8 and len(gpu_water['animation'])>=12, 'Water workload/animation coverage incomplete'
    assert {record['name'] for record in base_water['benchmarks']}=={record['name'] for record in gpu_water['benchmarks']}, 'Water benchmark inputs do not match'
    assert all(record['cpuWaterPixels']>0 for record in base_water['benchmarks']), 'Baseline water work was not exercised'
    assert all(record['cpuWaterPixels']==0 and record['gpuWaterDraws']>0 and record['gpuWaterFragmentSamples']>0 and not record['waterFallback'] for record in gpu_water['benchmarks']+gpu_water['animation']), 'Accelerated water still executes CPU synthesis or silently falls back'
    assert gpu_water['reuse'] and gpu_water['reuse'][0]['waterImageUploads']==0 and gpu_water['reuse'][0]['uploads']<=3, 'Paused water unexpectedly reuploads assets'
    for record in gpu_water['work']+gpu_water['benchmarks']+gpu_water['animation']:
        assert record['cacheBytes']<=record['cacheLimit'], 'Water cache exceeds its shared limit'
    assert menus['baselineSourceSha256']==sha(args.base_source)
    assert menus['results']['baseline']['missingTransitionPanels']>0 and menus['results']['baseline']['footerGapViolations']>0, 'Menu fixtures did not reproduce both regressions'
    assert menus['results']['fixed']['missingTransitionPanels']==0 and menus['results']['fixed']['footerGapViolations']==0, 'Menu regressions remain'
    assert menus['replayFullyOpenPixelExact'] and menus['classicResultsPixelExact'], 'Unrelated opened replay or Classic result pixels changed'
    fixed_menu=menus['results']['fixed']
    assert fixed_menu['transitionCases']>=240 and fixed_menu['intermediateEntryCases']>=72 and fixed_menu['intermediateExitCases']>=72, 'Replay animation coverage incomplete'
    assert fixed_menu['gatedInputCases']>=216 and fixed_menu['openedCases']>=24, 'Replay input/opened-state coverage incomplete'
    assert fixed_menu['footerCases']>=36 and fixed_menu['minFooterGap']==fixed_menu['maxFooterGap']==6, 'Results footer gap coverage incomplete'
    assert speed['speedChoices']==11 and speed['localizedCases']==7 and speed['checks']>=76, 'Speed-menu coverage incomplete'
    assert speed['productionCompileReportSha256']==sha(ROOT/'validation/java-ui164.json'), 'Speed test uses stale production classes'
    # Gameplay, saves, replay formats and the prepared engine are byte-identical.
    assert re.search(r'\bENGINE\s*=\s*161\s*;', (ROOT/'native/replay.h').read_text())
    package = json.loads((ROOT / 'build-native/offline-apk/package-report.json').read_text())
    packaging = json.loads((ROOT/'validation/android-package164.json').read_text())
    assert packaging['packageReportSha256'] == sha(ROOT/'build-native/offline-apk/package-report.json')
    assert packaging['unsignedApkSha256'] == package['apkSha256'] and packaging['inputsStableDuringPackaging']
    signed = json.loads((ROOT / 'validation/signed-package164.json').read_text())
    assert package['versionName'] == '1.8.22' and package['versionCode'] == 164
    assert package['applicationId']=='org.openbw.androidtest','Application identity changed'
    assert signed['apkSha256'] == sha(args.apk)
    assert signed['passed'] and signed['version']=='1.8.22' and signed['versionCode']==164,'Incorrect signed release version'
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
    source.update(('BUILD-1.8.22.txt', 'VALIDATION.md'))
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
        'projectName': 'StarDroid', 'version': '1.8.22', 'versionCode': 164,
        'status': 'Signed Android build', 'buildDate': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'ndk': 'r27d', 'api': 26, 'targetApi': 35, 'nativeEngineRebuilt': True,
        'nativeEngineVersion': 'StarDroid-1.8.22', 'nativeSimulationVersion': 161,
        'nearbyProtocolBuild': 161, 'multiplayerProtocolBuild': 161, 'saveSchema': 25, 'readableSaveSchemas': {'minimum': 1, 'maximum': 25},
        'baseSourceSha256': sha(args.base_source), 'applicationChangesFrom1821': changed_app, 'newApplicationSources': sorted(allowed_new_app), 'preparedEngineChanges': sorted(changed_engine),
        'nativeChanges': 'Water rendering optimization, game-speed label capitalization, results footer spacing and replay preview transition repair. No simulation, AI, save, replay, or multiplayer rules changed. Multiplayer retains161 and saves retain schema25.',
        'apk': signed, 'apkSigningEntries': signing_entries, 'nativeLibraries': native['libraries'], 'validation': reports,
        'nativeReconstructionReceipt': 'validation/source-reproduction164.json',
        'androidBuildReceipt': 'validation/android-build164.json',
        'preparedEngineSources': reconstruction['preparedEngineSources'],
        'sources': {n: sha(ROOT / n) for n in sorted(source)},
        'limitations': ['No physical Android or live wireless multiplayer test',
                        'No full retail campaign playthrough', 'Offline packaging; Android lint not run',
                        'Replay/results UI uses controlled fixtures; the reporter exact imported HD pack was unavailable',
                        'GPU tests use host EGL and controlled fixtures; no phone FPS or exact retail HD-art performance claim']}
    (ROOT / 'NATIVE-BUILD.json').write_text(json.dumps(manifest, indent=2) + '\n')
    manifest_digest = sha(ROOT/'NATIVE-BUILD.json')
    source.add('NATIVE-BUILD.json')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for name in sorted(source):
            archive.write(ROOT / name, 'StarDroid-1.8.22/' + name)
    with zipfile.ZipFile(args.output) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(source)
        for name,digest in {**manifest['sources'],'NATIVE-BUILD.json':manifest_digest}.items():
            assert hashlib.sha256(archive.read('StarDroid-1.8.22/'+name)).hexdigest() == digest, 'Archive changed during creation: '+name
    (args.output.parent / 'SHA256SUMS.txt').write_text('\n'.join(
        sha(p) + '  ' + p.name for p in (args.apk, args.output)) + '\n')
    print(json.dumps({'passed': True, 'sourceFiles': len(source), 'reports': len(reports),
                      'apkSha256': sha(args.apk), 'sourceSha256': sha(args.output)}))

if __name__ == '__main__':
    main()
