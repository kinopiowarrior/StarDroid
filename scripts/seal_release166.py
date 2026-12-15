#!/usr/bin/env python3
"""Validate release 1.8.24 inputs and create the distributable source archive."""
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
            if name == 'stagedSourceSha256':
                # Instrumented test copies are verified against their actual
                # compiled stage below, never against production source paths.
                continue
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
    assert sha(args.base_source) == '1fe62fc7e1fcbf7d9fa071c3e64452a06d6a5231780305cb4eb77f575acb763d', 'Unexpected baseline source archive'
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
            ('MainActivity','NativeSurface','NativeBridge')}
        assert set(changed_app) <= allowed_app, 'Unexpected app changes: ' + repr(changed_app)
        allowed_native = {'native/gpu_renderer.cpp','native/gpu_renderer.h','native/runtime.cpp'}
        rebuilt_libraries={'native-libs/'+abi+'/'+name for abi in ('arm64-v8a','x86_64')
                           for name in ('libopenbw.so','libsmacker.so','libstardroid_archive.so')}
        allowed_changes=allowed_app|allowed_native|rebuilt_libraries|{'VALIDATION.md','NATIVE-BUILD.json'}
        assert {n for n in old if n.startswith('native-libs/') and n.endswith('.so')}==rebuilt_libraries
        assert {str(p.relative_to(ROOT)) for p in (ROOT/'native-libs').rglob('*.so')}==rebuilt_libraries,'Unexpected rebuilt library inventory'
        # All six libraries are rebuilt from source. Smacker embeds __FILE__,
        # so its bytes depend on the checkout path even with unchanged source.
        # Source, build receipt and signed payload checks below still bind them.
        for name in old:
            assert (ROOT/name).is_file(), 'Historical input removed: '+name
            if name not in allowed_changes:
                assert hashlib.sha256(archive.read(prefix+name)).hexdigest()==sha(ROOT/name), 'Unrelated baseline input changed: '+name
            if name not in allowed_native and (name.startswith(('native/','vendor/','third_party/')) or (name.startswith('native-libs/') and name not in rebuilt_libraries)):
                assert hashlib.sha256(archive.read(prefix + name)).hexdigest() == sha(ROOT / name), 'Unrelated native input changed: '+name
            if name.startswith('patches/'):
                assert hashlib.sha256(archive.read(prefix+name)).hexdigest()==sha(ROOT/name), 'Historical patch changed: '+name
            if name.startswith(('tests/','scripts/','validation/','docs/')):
                assert hashlib.sha256(archive.read(prefix+name)).hexdigest()==sha(ROOT/name), 'Historical evidence or build input changed: '+name
        allowed_new_native = set()
        assert {str(p.relative_to(ROOT)) for p in (ROOT/'native').rglob('*') if p.is_file()} - old == allowed_new_native, 'Unexpected new native sources'
        assert {str(p.relative_to(ROOT)) for p in (ROOT/'patches').glob('*.patch')} == {n for n in old if n.startswith('patches/') and n.endswith('.patch')}, 'Patch inventory changed'
        assert hashlib.sha256(archive.read(prefix+'scripts/prepare_native.py')).hexdigest()==sha(ROOT/'scripts/prepare_native.py'), 'Preparation script changed'

    native = json.loads((ROOT / 'validation/android-build166.json').read_text())
    reconstruction = json.loads((ROOT / 'validation/source-reproduction166.json').read_text())
    assert native['passed'] and reconstruction['passed']
    assert native['sourceStableDuringBuild'] and reconstruction['sourcesUnchangedDuringReproduction'], 'Production changed during build or reproduction'
    assert native['ndk']=='r27d' and native['api']==26, 'Unexpected native toolchain or target'
    assert {item['abi'] for item in native['abis']}=={'arm64-v8a','x86_64'} and len(native['abis'])==2, 'Both Android ABIs must be rebuilt'
    expected_native_inputs = {str(p.relative_to(ROOT)) for folder in ('native','native-engine','vendor','third_party','patches')
                              for p in (ROOT/folder).rglob('*') if p.is_file()}
    expected_native_inputs.update(('UPSTREAM.json','CAMPAIGN-BUILD.json','scripts/prepare_native.py',
        'scripts/prepare_presentation.py','scripts/prepare_feedback.py','scripts/build_native_engine.py',
        'scripts/build_vpx.py','scripts/build_unrar.py','scripts/build_native166.py'))
    assert set(native['sourceSha256'])==expected_native_inputs, 'Incomplete native source binding inventory'
    assert set(native['libraries'])==rebuilt_libraries, 'Incomplete native build library inventory'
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
    assert reconstruction['patches']=={str(p.relative_to(ROOT)):sha(p) for p in sorted((ROOT/'patches').glob('*.patch'))}, 'Incomplete patch reconstruction inventory'
    assert reconstruction['generatedSources']=={str(p.relative_to(ROOT)):sha(p) for p in sorted((ROOT/'native/generated').glob('*.cpp'))}, 'Generated source reconstruction mismatch'

    reports = {}
    required = {'android-build166.json','android-package166.json','source-reproduction166.json','signed-package166.json',
                'render-defaults166.json','options166.json','stars166.json','java-ui166.json','protocol166.json',
                'import-generation166.json','independent-review166.json'}
    present = {p.name for p in (ROOT / 'validation').glob('*166.json')}
    assert required <= present, 'Missing reports: ' + repr(required - present)
    for path in sorted((ROOT / 'validation').glob('*166.json')):
        report = json.loads(path.read_text())
        assert report.get('passed') is True, 'Failed report: ' + path.name
        assert report.get('build', report.get('versionCode')) == 166, 'Wrong report build: ' + path.name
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
    protocol=json.loads((ROOT/'validation/protocol166.json').read_text())
    assert protocol['acceptedNearby']==protocol['acceptedRoom']==161,'Unchanged simulation must retain matching 161 peers'
    assert protocol['checks'] >= 70 and protocol['rejectedNearby'] == [160,159,158,151,137] and protocol['rejectedRoom'] == [160,159,158,151,87], 'Protocol regression coverage incomplete'
    imports=json.loads((ROOT/'validation/import-generation166.json').read_text())
    assert imports['requiredExtractionRevision']==1 and imports['sourceUnchangedDuringRun'], 'Import compatibility contract changed'
    assert imports['results']==[{'passed':True,'cases':16},{'passed':True,'checks':18}], 'Import transaction or launch-gate coverage incomplete'
    java=json.loads((ROOT/'validation/java-ui166.json').read_text())
    expected_java={str(p.relative_to(ROOT)) for p in (ROOT/'app/src/main/java').rglob('*.java')}
    assert set(java['sourceSha256'])==expected_java|{'vendor/android-resource-cache/R.java','tests/run_java_ui166.py'}, 'Incomplete Java compilation inventory'
    rendering=json.loads((ROOT/'validation/render-defaults166.json').read_text())
    options=json.loads((ROOT/'validation/options166.json').read_text())
    stars=json.loads((ROOT/'validation/stars166.json').read_text())
    assert rendering['baselineSourceSha256']==sha(args.base_source)
    assert options['baselineSourceSha256']==sha(args.base_source)
    assert stars['baselineSourceSha256']==sha(args.base_source)
    assert options['sourceUnchangedDuringRun'] is True
    option_contract=('normalMenusUnchanged','testOptionsRemoved','legacyPreferencesRetired',
        'normalFpsPreserved','ordinaryRendererEffectsPreserved','noSimulationCommands',
        'nativePreferenceOverridesRemoved')
    assert all(options.get(key) is True for key in option_contract), 'Menu or preference contract failed'
    for key,count in (('baseline',4279),('candidate',4103)):
        result=options['results'][key]
        assert result['passed'] is True and result['checks']>=count
        assert result['migrationCases']==144 and result['menuLayouts']==12 and result['callbacks']==80
        assert result['comparisonRecords']==234 and result['simulationCommands']==0
    assert options['comparisonRecords']==234
    assert {app_prefix+n+'.java' for n in ('MainActivity','NativeSurface','NativeBridge','FpsOverlay161','RendererSettings')}|{'native/runtime.cpp'} <= set(options['sourceSha256']), 'Options tests omitted production inputs'
    assert stars['sourceStableDuringRun'] is True and stars['result']['passed'] is True
    assert stars['result']['checks']>=117367 and stars['result']['cameras']==4
    star_contract=('productionDependenciesUnchangedFrom165',
        'fullFootprintCullingMatchesIndependentPerSampleOracle','negativeAndSubtileCamerasCovered',
        'acceptedBatchDestinationGeometryAndLayerOrderPreserved','declinedBatchCropFallbackPreserved',
        'sourceCropsWithinAtlas','currentFrameFullOpacityRequiredForCulling',
        'translucentTerrainDoesNotCullStars','frameChangeClearsOcclusion',
        'denseBatchStagingBoundedTo4096','denseBatchAuthoredOrderPreserved',
        'emptyTerrainSkippedOnlyOnOptimizedPath','partialTerrainRetained','missingTerrainArtFallbackPreserved')
    assert all(stars['coverage'].get(key) is True for key in star_contract), 'Star batching or culling coverage incomplete'
    assert set(stars['sourceSha256'])==set(stars['baselineComparedSha256'])|{'tests/run_stars166.py'}
    with zipfile.ZipFile(args.base_source) as archive:
        for name,digest in stars['baselineComparedSha256'].items():
            assert digest==stars['sourceSha256'][name]==hashlib.sha256(archive.read(prefix+name)).hexdigest(), 'Star baseline input mismatch: '+name
    # Automatic policy, retained effects and capability recovery are exercised
    # against the exact delivered build with both former test switches enabled.
    render_contract=('sourceStableDuringRun','automaticPolicyExercised',
        'normalMatches165BothEnabled','classicAndEffectsOffPreserved','zoomHysteresisPassed',
        'contextAndCacheRecoveryPassed','fallbackIsolationPassed')
    assert all(rendering.get(key) is True for key in render_contract), 'Automatic rendering contract failed'
    assert rendering['realGLES'] is True
    coverage=rendering['coverage']
    assert coverage['isolatedEffects']==['water','heat','foliage']
    assert coverage['artContracts']==['classic','remastered-material','cartoon-no-material']
    assert all(coverage.get(key) is True for key in ('fogAndDeferredUnderlay','starsBatchingAndAtomicFallback','enhancedEffectsOffOn','sharedFrameWaterFoliageMaterialFog'))
    assert coverage['densityTransitions']==[.70,.75]
    faults=['water-field','heat-field','foliage-field','field-shader','field-fbo','field-budget','star-shader','star-vao']
    assert coverage['optionalFailures']==faults, 'Optional GPU failure coverage incomplete'
    assert allowed_native<=set(rendering['sourceSha256']), 'Rendering tests omitted changed native sources'
    assert set(rendering['densityWork'])=={'water','heat','foliage'}
    for effect,work in rendering['densityWork'].items():
        full=work['fullDensityFragmentSamples']; adaptive=work['adaptiveDensityFragmentSamples']
        assert 0<adaptive<full, 'Adaptive GPU work did not decrease: '+effect
        assert abs(work['reductionFraction']-(1-adaptive/full))<0.000001, 'Incorrect GPU work metric: '+effect
    assert set(rendering['compiled'])=={'baseline','candidate'}
    work_root=None
    for variant,compiled in rendering['compiled'].items():
        binary=Path(compiled['command'][-1]).resolve()
        assert binary.is_relative_to((ROOT/'build-native').resolve()) and binary.name=='probe'
        stage=binary.parent
        assert stage.name==variant
        if work_root is None: work_root=stage.parent
        assert work_root==stage.parent
        assert sha(binary)==compiled['binarySha256'], 'Changed GLES test binary'
        inventory={str(p.relative_to(stage)):sha(p) for p in stage.rglob('*') if p.is_file() and p.suffix in ('.cpp','.h')}
        assert inventory==compiled['stagedSourceSha256'], 'Compiled GLES stage changed: '+variant
    assert set(rendering['runs'])=={'baseline','candidate','direct-oracle','crop-oracle'}|set(faults)
    for label,run in rendering['runs'].items():
        assert run['result']['passed'] is True and run['result']['automaticPolicyCalls']>20
        captures=work_root/'runs'/label/'captures'
        assert {p.name:sha(p) for p in captures.glob('*.rgba')}==run['capturesSha256'], 'GLES capture changed: '+label
        assert sha(captures.parent/'run.log')==run['logSha256'], 'GLES execution log changed: '+label
    normal=rendering['runs']['candidate']
    assert normal['capturesSha256']==rendering['runs']['baseline']['capturesSha256'], 'Default GPU output changed from enabled build165 tests'
    assert coverage['normalCaptureCount']==len(normal['capturesSha256']) and coverage['normalCaptureCount']>=242
    assert coverage['legacyBasicCases']>=24
    assert normal['result']['checks']>=2422 and normal['result']['automaticPolicyCalls']>=224
    assert normal['zoom']==rendering['runs']['baseline']['zoom'] and len(normal['zoom'])==10
    assert all(row['automatic162'] for row in normal['work'])
    assert all(row['cpuWaterPixels']==row['cpuHeatPixels']==row['cpuFoliagePixels']==0 for row in normal['work'])
    assert any(row['batchedStars']>0 for row in normal['work'])
    assert any(row['fieldPasses']>0 for row in normal['work'])
    assert any(row['fogGridPasses']>0 for row in normal['work'])
    assert coverage['exactComparisonCount']==len(rendering['comparisons']) and coverage['exactComparisonCount']>=474
    for key,comparison in rendering['comparisons'].items():
        label,name=key.split(':',1)
        assert comparison['maxChannelDelta']==0
        assert comparison['sha256']==rendering['runs'][label]['capturesSha256'][name]==rendering['runs'][comparison['oracle']]['capturesSha256'][name]
    for fault in faults:
        run=rendering['runs'][fault]
        assert run['capturesSha256'] and run['capturesSha256'].keys()<=normal['capturesSha256'].keys()
        assert all(any(name.startswith(kind+'-') for name in run['capturesSha256']) for kind in ('water','heat','foliage','stars'))
        for row in run['work']:
            assert row['cpuWaterPixels']==row['cpuHeatPixels']==row['cpuFoliagePixels']==0
            assert not (row['waterFallback'] or row['heatFallback'] or row['foliageFallback'])
        assert all(fault+':'+name in rendering['comparisons'] for name in run['capturesSha256'])
    review=json.loads((ROOT/'validation/independent-review166.json').read_text())
    assert review['baselineSourceSha256']==sha(args.base_source) and review['sourceStable'] is True
    assert review['unresolvedFindings']==[] and isinstance(review['checks'],list) and review['checks'], 'Independent review incomplete'
    reviewed_production=(set(changed_app)-{'app/build.gradle'})|allowed_new_app|allowed_new_native
    reviewed_production.update(name for name in allowed_native if name in native['sourceSha256'])
    assert reviewed_production<=set(review['sourceSha256']), 'Independent review missed changed production inputs'
    assert {'validation/render-defaults166.json','validation/options166.json','validation/stars166.json'}<=set(review['regressionReports']), 'Independent review omitted feature reports'
    for name,digest in review['regressionReports'].items():
        assert name in reports and sha(ROOT/name)==digest, 'Independent review refers to stale or unsealed evidence: '+name
    # The prepared engine, gameplay/AI rules and simulation protocol are unchanged.
    assert re.search(r'\bENGINE\s*=\s*161\s*;', (ROOT/'native/replay.h').read_text())
    package = json.loads((ROOT / 'build-native/offline-apk/package-report.json').read_text())
    packaging = json.loads((ROOT/'validation/android-package166.json').read_text())
    expected_packaging={str(p.relative_to(ROOT)) for folder in ('app','native-libs')
                        for p in (ROOT/folder).rglob('*') if p.is_file()}
    assert set(packaging['sourceSha256'])==expected_packaging|{'scripts/package_android_offline.py','scripts/package_release166.py'}, 'Incomplete package source bindings'
    assert packaging['packageReportSha256'] == sha(ROOT/'build-native/offline-apk/package-report.json')
    assert packaging['unsignedApkSha256'] == package['apkSha256'] and packaging['inputsStableDuringPackaging']
    signed = json.loads((ROOT / 'validation/signed-package166.json').read_text())
    assert package['versionName'] == '1.8.24' and package['versionCode'] == 166
    assert package['applicationId']=='org.openbw.androidtest','Application identity changed'
    assert signed['apkSha256'] == sha(args.apk)
    assert signed['passed'] and signed['version']=='1.8.24' and signed['versionCode']==166,'Incorrect signed release version'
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
    source.update(('BUILD-1.8.24.txt', 'VALIDATION.md'))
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
        'projectName': 'StarDroid', 'version': '1.8.24', 'versionCode': 166,
        'status': 'Signed Android build', 'buildDate': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'ndk': 'r27d', 'api': 26, 'targetApi': 35, 'nativeEngineRebuilt': True,
        'nativeEngineVersion': 'StarDroid-1.8.24', 'nativeSimulationVersion': 161,
        'nearbyProtocolBuild': 161, 'multiplayerProtocolBuild': 161, 'saveSchema': 25, 'readableSaveSchemas': {'minimum': 1, 'maximum': 25},
        'baseSourceSha256': sha(args.base_source), 'applicationChangesFrom1823': changed_app, 'newApplicationSources': sorted(allowed_new_app), 'preparedEngineChanges': sorted(changed_engine),
        'nativeChanges': 'Former GPU optimization tests now run automatically with safe fallback; removed experimental menu switches and obsolete preferences while retaining normal Video Options FPS. No simulation, AI, save, replay, or multiplayer rules changed. Multiplayer retains 161 and saves retain schema 25.',
        'apk': signed, 'apkSigningEntries': signing_entries, 'nativeLibraries': native['libraries'], 'validation': reports,
        'nativeReconstructionReceipt': 'validation/source-reproduction166.json',
        'androidBuildReceipt': 'validation/android-build166.json',
        'preparedEngineSources': reconstruction['preparedEngineSources'],
        'sources': {n: sha(ROOT / n) for n in sorted(source)},
        'limitations': ['No physical Android or live wireless multiplayer test',
                        'No full retail campaign playthrough', 'Offline packaging; Android lint not run',
                        'Rendering and HUD checks use controlled fixtures; the reporter exact imported HD pack was unavailable',
                        'GPU tests use host EGL and controlled fixtures; no phone FPS or exact retail HD-art performance claim']}
    (ROOT / 'NATIVE-BUILD.json').write_text(json.dumps(manifest, indent=2) + '\n')
    manifest_digest = sha(ROOT/'NATIVE-BUILD.json')
    source.add('NATIVE-BUILD.json')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for name in sorted(source):
            archive.write(ROOT / name, 'StarDroid-1.8.24/' + name)
    with zipfile.ZipFile(args.output) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(source)
        for name,digest in {**manifest['sources'],'NATIVE-BUILD.json':manifest_digest}.items():
            assert hashlib.sha256(archive.read('StarDroid-1.8.24/'+name)).hexdigest() == digest, 'Archive changed during creation: '+name
    (args.output.parent / 'SHA256SUMS.txt').write_text('\n'.join(
        sha(p) + '  ' + p.name for p in (args.apk, args.output)) + '\n')
    print(json.dumps({'passed': True, 'sourceFiles': len(source), 'reports': len(reports),
                      'apkSha256': sha(args.apk), 'sourceSha256': sha(args.output)}))

if __name__ == '__main__':
    main()
