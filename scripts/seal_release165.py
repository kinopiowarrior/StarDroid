#!/usr/bin/env python3
"""Validate release 1.8.23 inputs and create the distributable source archive."""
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
    assert sha(args.base_source) == '0fd0acd55c4cff65d2df7c830954b2a983f16f4ba3a9c2e4ab6fd2884aab6659', 'Unexpected baseline source archive'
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
        allowed_new_app = {app_prefix+'HudCache165.java'}
        assert new_app - old_app == allowed_new_app, 'Unexpected app inventory additions'
        assert old_app <= new_app, 'Removed app sources'
        changed_app = sorted(n for n in old_app if hashlib.sha256(archive.read(prefix + n)).hexdigest() != sha(ROOT / n))
        allowed_app = {'app/build.gradle'} | {app_prefix+n+'.java' for n in
            ('NativeHud','RemasteredArt','NativeArt')}
        assert set(changed_app) <= allowed_app, 'Unexpected app changes: ' + repr(changed_app)
        allowed_native = {'native/remastered/terrain.h','native/remastered/terrain_foliage.h','native/remastered/compositor.h','native/remastered/gpu_scene.h','native/gpu_renderer.cpp','native/gpu_renderer.h','native/runtime.cpp'}
        rebuilt_libraries={'native-libs/'+abi+'/'+name for abi in ('arm64-v8a','x86_64')
                           for name in ('libopenbw.so','libsmacker.so','libstardroid_archive.so')}
        allowed_changes=allowed_app|allowed_native|rebuilt_libraries|{'scripts/prepare_native.py','VALIDATION.md','NATIVE-BUILD.json'}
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
            if name.startswith(('tests/','scripts/','validation/','docs/')) and name != 'scripts/prepare_native.py':
                assert hashlib.sha256(archive.read(prefix+name)).hexdigest()==sha(ROOT/name), 'Historical evidence or build input changed: '+name
        allowed_new_native = {'native/minimap_cache165.h','native/remastered/fog_grid165.h','native/remastered/indexed_fallback165.h'}
        assert {str(p.relative_to(ROOT)) for p in (ROOT/'native').rglob('*') if p.is_file()} - old == allowed_new_native, 'Unexpected new native sources'
        new_patches = {str(p.relative_to(ROOT)) for p in (ROOT/'patches').glob('*.patch')} - old
        assert new_patches == {'patches/native-render165.patch'}, 'Unexpected patch inventory change'
        # The only historical build-script exception is appending the reviewed
        # presentation patch while retaining every old patch and backup byte.
        old_prepare=archive.read(prefix+'scripts/prepare_native.py').decode('utf-8')
        suffix_anchor="'157.patch', '158.patch')) else []"
        apply_anchor="    for source in fresh.rglob('*'):\n"
        assert old_prepare.count(suffix_anchor)==old_prepare.count(apply_anchor)==1
        expected_prepare=old_prepare.replace(suffix_anchor,"'157.patch', '158.patch', '165.patch')) else []",1)
        expected_prepare=expected_prepare.replace(apply_anchor,"    apply_source_patch(fresh, 'native-render165.patch')\n"+apply_anchor,1)
        assert (ROOT/'scripts/prepare_native.py').read_text()==expected_prepare, 'Unexpected preparation-script changes'

    native = json.loads((ROOT / 'validation/android-build165.json').read_text())
    reconstruction = json.loads((ROOT / 'validation/source-reproduction165.json').read_text())
    assert native['passed'] and reconstruction['passed']
    assert native['sourceStableDuringBuild'] and reconstruction['sourcesUnchangedDuringReproduction'], 'Production changed during build or reproduction'
    assert native['ndk']=='r27d' and native['api']==26, 'Unexpected native toolchain or target'
    assert {item['abi'] for item in native['abis']}=={'arm64-v8a','x86_64'} and len(native['abis'])==2, 'Both Android ABIs must be rebuilt'
    expected_native_inputs = {str(p.relative_to(ROOT)) for folder in ('native','native-engine','vendor','third_party','patches')
                              for p in (ROOT/folder).rglob('*') if p.is_file()}
    expected_native_inputs.update(('UPSTREAM.json','CAMPAIGN-BUILD.json','scripts/prepare_native.py',
        'scripts/prepare_presentation.py','scripts/prepare_feedback.py','scripts/build_native_engine.py',
        'scripts/build_vpx.py','scripts/build_unrar.py','scripts/build_native165.py'))
    assert set(native['sourceSha256'])==expected_native_inputs, 'Incomplete native source binding inventory'
    assert set(native['libraries'])==rebuilt_libraries, 'Incomplete native build library inventory'
    prepared = reconstruction['preparedEngineSources']
    assert set(prepared) == set(baseline_prepared), 'Unexpected prepared engine inventory change'
    allowed_engine = {'ui/ui.h'}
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
    required = {'android-build165.json','android-package165.json','source-reproduction165.json','signed-package165.json',
                'performance165.json','hud165.json','engine-render165.json','minimap-cache165.json',
                'java-ui165.json','protocol165.json','import-generation165.json','independent-review165.json'}
    present = {p.name for p in (ROOT / 'validation').glob('*165.json')}
    assert required <= present, 'Missing reports: ' + repr(required - present)
    for path in sorted((ROOT / 'validation').glob('*165.json')):
        report = json.loads(path.read_text())
        assert report.get('passed') is True, 'Failed report: ' + path.name
        assert report.get('build', report.get('versionCode')) == 165, 'Wrong report build: ' + path.name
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
    protocol=json.loads((ROOT/'validation/protocol165.json').read_text())
    assert protocol['acceptedNearby']==protocol['acceptedRoom']==161,'Unchanged simulation must retain matching 161 peers'
    assert protocol['checks'] >= 70 and protocol['rejectedNearby'] == [160,159,158,151,137] and protocol['rejectedRoom'] == [160,159,158,151,87], 'Protocol regression coverage incomplete'
    imports=json.loads((ROOT/'validation/import-generation165.json').read_text())
    assert imports['requiredExtractionRevision']==1 and imports['sourceUnchangedDuringRun'], 'Import compatibility contract changed'
    assert imports['results']==[{'passed':True,'cases':16},{'passed':True,'checks':18}], 'Import transaction or launch-gate coverage incomplete'
    java=json.loads((ROOT/'validation/java-ui165.json').read_text())
    expected_java={str(p.relative_to(ROOT)) for p in (ROOT/'app/src/main/java').rglob('*.java')}
    assert set(java['sourceSha256'])==expected_java|{'vendor/android-resource-cache/R.java','tests/run_java_ui165.py'}, 'Incomplete Java compilation inventory'
    # Validate measured per-path results, not just a report's top-level pass.
    performance=json.loads((ROOT/'validation/performance165.json').read_text())
    hud=json.loads((ROOT/'validation/hud165.json').read_text())
    engine=json.loads((ROOT/'validation/engine-render165.json').read_text())
    minimap=json.loads((ROOT/'validation/minimap-cache165.json').read_text())
    assert all(report['passed'] for report in (performance,hud,engine,minimap))
    assert performance['baselineSourceSha256']==sha(args.base_source)
    assert hud['baselineSourceSha256']==sha(args.base_source)
    assert engine['baselineSourceSha256']==sha(args.base_source)
    for key in ('waterUnchangedWithinInheritedTolerance','cpuFallbackExact','heatWorkReduced','foliageWorkReduced',
                'compactFogExact','compactFogWorkReduced','underlayExact','underlayWorkReduced',
                'lifecycleChecksPassed','cacheBoundsPassed','sourceUnchangedDuringRun'):
        assert performance[key] is True, 'Renderer invariant failed: '+key
    assert performance['physicalAndroidTested'] is False
    assert performance['maxAllowedHeatUnlitChannelDelta']==1 and performance['maxAllowedHeatLitChannelDelta']==3
    variants=performance['results']
    assert set(variants)=={'baseline','candidate','fallback'}
    baseline=variants['baseline']; candidate=variants['candidate']; fallback=variants['fallback']
    capture_names=set(baseline['capturesSha256'])
    assert len(capture_names)>=581 and set(performance['baselineComparisons'])==capture_names, 'Incomplete baseline capture comparison'
    for name,variant in variants.items():
        assert variant['passed'] and variant['result']['passed'] and variant['result']['realGLES']
        assert variant['result']['physicalAndroidTested'] is False and variant['result']['contextRecoveryExact']
        assert variant['result']['cases']>=229 and variant['basicCases']>=24, 'Renderer path coverage incomplete: '+name
        assert set(variant['capturesSha256'])==capture_names, 'Different renderer capture inventory: '+name
        for key in ('cache','foliageCache','fogCache'):
            assert variant[key] and all(all(value is True for value in result.values()) for result in variant[key]), 'Renderer lifecycle/cache regression: '+key
        for result in variant['result']['results']:
            assert 0<=result['maxChannelDelta']<=result['tolerance']<=3, 'CPU/GPU pixel comparison failed'
    assert fallback['capturesSha256']==baseline['capturesSha256'], 'Unsupported-feature fallback changed baseline pixels'
    for name,result in performance['baselineComparisons'].items():
        allowed=(3 if 'dynamic-lights' in name or 'field-' in name else 1) if name.startswith(('heat-','retained-heat-')) and not name.endswith('-cpu.rgba') else 0
        assert result['tolerance']==allowed and 0<=result['maxChannelDelta']<=allowed, 'Unapproved baseline pixel difference: '+name
        if allowed==0:
            assert candidate['capturesSha256'][name]==baseline['capturesSha256'][name], 'Exact renderer capture differs: '+name
    assert len(baseline['benchmarks'])==len(candidate['benchmarks'])==16
    for before,after in zip(baseline['benchmarks'],candidate['benchmarks']):
        assert before['name']==after['name'] and after['cpuWaterPixels']==0
        assert after['cacheBytes']<=after['cacheLimit']==100663296, 'Shared GPU cache bound changed'
        if after['name'].startswith('heat-'):
            assert before['cpuHeatPixels']>0 and after['cpuHeatPixels']==0 and after['gpuHeatDraws']>0
            assert after['uploadedBytes']*8<before['uploadedBytes'] and after['uploads']*8<before['uploads'], 'Heat workload did not fall'
    assert len(baseline['foliageBenchmarks'])==len(candidate['foliageBenchmarks'])==4
    for before,after in zip(baseline['foliageBenchmarks'],candidate['foliageBenchmarks']):
        assert before['name']==after['name'] and before['cpuFoliagePixels']>0 and after['cpuFoliagePixels']==0
        assert after['gpuFoliageDraws']>0 and after['cpuScratchBytes']==0
        # Small exact coordinate maps remain CPU work; these counters describe
        # the eliminated full RGBA expansion, not all CPU preparation.
        assert after['cpuMappingEntries']>0 and after['mappingUniformBytes']>0
        assert after['uploadedBytes']<before['uploadedBytes'] and after['uploads']<before['uploads']
        assert after['cacheBytes']<=after['cacheLimit']==100663296
    assert candidate['foliageReuse'][0]['atlasUploads']==0
    assert len(baseline['fogBenchmarks'])==len(candidate['fogBenchmarks'])==2
    for before,after in zip(baseline['fogBenchmarks'],candidate['fogBenchmarks']):
        assert before['name']==after['name'] and before['cpuInterpolatedPixels']>0
        assert after['cpuInterpolatedPixels']==after['cpuFogSampleCalls']==0 and after['gpuGridPasses']==1
        assert after['uploadedBytes']<before['uploadedBytes']
    assert candidate['fogReuse'][0]['gridUploadedBytes']==0
    assert len(baseline['underlayBenchmarks'])==len(candidate['underlayBenchmarks'])==1
    assert baseline['underlayBenchmarks'][0]['cpuUnderlayPixels']==512*384
    assert candidate['underlayBenchmarks'][0]['cpuUnderlayPixels']==0 and candidate['underlayBenchmarks'][0]['deferredTiles']==192
    assert engine['sourcesUnchangedDuringRun'] is True
    assert engine['baselinePreparedUiSha256']==baseline_prepared['ui/ui.h'], 'Engine reference is not delivered build164'
    engine_result=engine['result']
    assert engine_result['passed'] and engine_result['checks']>=315535
    assert engine_result['fogCases']>=384 and engine_result['terrainCases']>=24
    assert engine_result['actualPreparedEngineMethods'] and engine_result['classicIndexedFallbackExact']
    assert engine_result['realGLES'] is False, 'Review changed engine-adapter test scope'
    assert [step['name'] for step in engine['steps']]==['compile','run'] and all(step['exitCode']==0 for step in engine['steps'])
    assert hud['sourceUnchangedDuringRun'] is True and hud['physicalDeviceTested'] is False
    hud_work=hud['results']
    for key,minimum in (('checks',5714),('commandComparisons',336),('pixelComparisons',89),('textComparisons',1584),('liveCargoComparisons',100)):
        assert hud_work[key]>=minimum, 'HUD differential coverage incomplete: '+key
    assert hud_work['stableDisplays']==1001 and hud_work['stableNativeWireRasters']==1
    assert hud_work['unchangedHdCalls']==1000 and hud_work['fontLayoutStableRepeats']==1000
    for key in ('unchangedHdPixelReads','unchangedHdAtlasLookups','unchangedHdWrites','liveCargoRecolors','allocatedBytes1000CachedHdCalls','fontLayoutRepeatGlyphMetricCalls'):
        assert hud_work[key]==0, 'HUD cache workload regression: '+key
    assert hud_work['allocatedBytes1000BaselineHdCalls']>0
    assert 0<=hud_work['allocatedBytes1000CachedTextCalls']<hud_work['allocatedBytes1000BaselineTextCalls'], 'Text cache did not reduce allocations'
    assert minimap['baselineSourceSha256']==sha(args.base_source)
    for key in ('sourceStable','exactPixels','originalMinimapRendererUnchanged','eudBypass','alertBypass','lifecycleInvalidation','workReduced'):
        assert minimap[key] is True, 'Minimap cache invariant failed: '+key
    assert minimap['physicalAndroidTested'] is False, 'Review changed minimap test scope'
    minimap_work=minimap['result']
    assert minimap_work['passed'] and minimap_work['checks']>=821 and minimap_work['cases']>=273
    assert minimap_work['rngUnchanged'] and minimap_work['clockUnchanged'], 'Minimap caching changed simulation state'
    assert minimap_work['displayFrames']==120 and minimap_work['simulationTicks']==24
    assert minimap_work['rebuilds']==24 and minimap_work['skippedRebuilds']==96, 'Minimap workload regression'
    assert set(minimap['jniWiringGuards'])=={'generationQuery','closeInvalidation','saveRestoreInvalidation','packInvalidation','cpuSeekPump','gpuSeekPump','newBitmapCopy','alertBypass','weakBitmapRetention','pausedCommandInvalidation'}, 'Minimap lifecycle/JNI coverage incomplete'
    review=json.loads((ROOT/'validation/independent-review165.json').read_text())
    assert review['baselineSourceSha256']==sha(args.base_source) and review['sourceStable'] is True
    assert review['unresolvedFindings']==[] and isinstance(review['checks'],list) and review['checks'], 'Independent review incomplete'
    reviewed_production=(set(changed_app)-{'app/build.gradle'})|allowed_new_app|allowed_new_native
    reviewed_production.update(name for name in allowed_native if name in native['sourceSha256'])
    reviewed_production.update(('native-engine/ui/ui.h','patches/native-render165.patch','scripts/prepare_native.py'))
    assert reviewed_production<=set(review['sourceSha256']), 'Independent review missed changed production inputs'
    assert {'validation/'+name for name in ('performance165.json','hud165.json','engine-render165.json','minimap-cache165.json')}<=set(review['regressionReports']), 'Independent review omitted feature reports'
    for name,digest in review['regressionReports'].items():
        assert name in reports and sha(ROOT/name)==digest, 'Independent review refers to stale or unsealed evidence: '+name
    # AI/gameplay rules and simulation protocol remain unchanged; ui/ui.h only
    # changes presentation preparation, fog drawing, and terrain underlays.
    assert re.search(r'\bENGINE\s*=\s*161\s*;', (ROOT/'native/replay.h').read_text())
    package = json.loads((ROOT / 'build-native/offline-apk/package-report.json').read_text())
    packaging = json.loads((ROOT/'validation/android-package165.json').read_text())
    expected_packaging={str(p.relative_to(ROOT)) for folder in ('app','native-libs')
                        for p in (ROOT/folder).rglob('*') if p.is_file()}
    assert set(packaging['sourceSha256'])==expected_packaging|{'scripts/package_android_offline.py','scripts/package_release165.py'}, 'Incomplete package source bindings'
    assert packaging['packageReportSha256'] == sha(ROOT/'build-native/offline-apk/package-report.json')
    assert packaging['unsignedApkSha256'] == package['apkSha256'] and packaging['inputsStableDuringPackaging']
    signed = json.loads((ROOT / 'validation/signed-package165.json').read_text())
    assert package['versionName'] == '1.8.23' and package['versionCode'] == 165
    assert package['applicationId']=='org.openbw.androidtest','Application identity changed'
    assert signed['apkSha256'] == sha(args.apk)
    assert signed['passed'] and signed['version']=='1.8.23' and signed['versionCode']==165,'Incorrect signed release version'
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
    source.update(('BUILD-1.8.23.txt', 'VALIDATION.md'))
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
        'projectName': 'StarDroid', 'version': '1.8.23', 'versionCode': 165,
        'status': 'Signed Android build', 'buildDate': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'ndk': 'r27d', 'api': 26, 'targetApi': 35, 'nativeEngineRebuilt': True,
        'nativeEngineVersion': 'StarDroid-1.8.23', 'nativeSimulationVersion': 161,
        'nearbyProtocolBuild': 161, 'multiplayerProtocolBuild': 161, 'saveSchema': 25, 'readableSaveSchemas': {'minimum': 1, 'maximum': 25},
        'baseSourceSha256': sha(args.base_source), 'applicationChangesFrom1822': changed_app, 'newApplicationSources': sorted(allowed_new_app), 'preparedEngineChanges': sorted(changed_engine),
        'nativeChanges': 'GPU lava/heat and foliage rendering, compact visual fog, safe opaque HD terrain underlay omission, and HUD/minimap preparation caching. No simulation, AI, save, replay, or multiplayer rules changed. Multiplayer retains161 and saves retain schema25.',
        'apk': signed, 'apkSigningEntries': signing_entries, 'nativeLibraries': native['libraries'], 'validation': reports,
        'nativeReconstructionReceipt': 'validation/source-reproduction165.json',
        'androidBuildReceipt': 'validation/android-build165.json',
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
            archive.write(ROOT / name, 'StarDroid-1.8.23/' + name)
    with zipfile.ZipFile(args.output) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(source)
        for name,digest in {**manifest['sources'],'NATIVE-BUILD.json':manifest_digest}.items():
            assert hashlib.sha256(archive.read('StarDroid-1.8.23/'+name)).hexdigest() == digest, 'Archive changed during creation: '+name
    (args.output.parent / 'SHA256SUMS.txt').write_text('\n'.join(
        sha(p) + '  ' + p.name for p in (args.apk, args.output)) + '\n')
    print(json.dumps({'passed': True, 'sourceFiles': len(source), 'reports': len(reports),
                      'apkSha256': sha(args.apk), 'sourceSha256': sha(args.output)}))

if __name__ == '__main__':
    main()
