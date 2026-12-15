#!/usr/bin/env python3
"""Validate release 1.8.18 inputs and create the distributable source archive."""
from pathlib import Path
import argparse, base64, datetime, hashlib, json, zipfile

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
    assert sha(args.base_source) == '45734ebbaefa446f74e60f170f4f65935820f19399ac646da7488631524d1f4d', 'Unexpected baseline source archive'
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
        allowed_new_app = {app_prefix + n + '.java' for n in ('ImportGeneration160','ReplayMenuLayout160')}
        assert new_app - old_app == allowed_new_app, 'Unexpected app inventory additions'
        assert old_app <= new_app, 'Removed app sources'
        changed_app = sorted(n for n in old_app if hashlib.sha256(archive.read(prefix + n)).hexdigest() != sha(ROOT / n))
        allowed_app = {'app/build.gradle'} | {app_prefix+n+'.java' for n in
            ('NativeSurface','NativeGlue','NativeResults','MatchSetup','MatchOutcome','NearbyProtocol','RoomProtocol','MainActivity','RemasteredPack','Hd2SpritePack')}
        assert set(changed_app) <= allowed_app, 'Unexpected app changes: ' + repr(changed_app)
        allowed_native = {'native/replay.h'}
        for name in old:
            if name not in allowed_native and (name.startswith(('native/','vendor/','third_party/')) or (name.startswith('native-libs/') and not name.endswith('/libopenbw.so'))):
                assert hashlib.sha256(archive.read(prefix + name)).hexdigest() == sha(ROOT / name), 'Unrelated native input changed: '+name
            if name.startswith('patches/'):
                assert hashlib.sha256(archive.read(prefix+name)).hexdigest()==sha(ROOT/name), 'Historical patch changed: '+name
        allowed_new_native = set()
        assert {str(p.relative_to(ROOT)) for p in (ROOT/'native').rglob('*') if p.is_file()} - old == allowed_new_native, 'Unexpected new native sources'
        new_patches = {str(p.relative_to(ROOT)) for p in (ROOT/'patches').glob('*.patch')} - old
        assert new_patches == {'patches/native-ai160.patch'}, 'Unexpected patch additions'

    native = json.loads((ROOT / 'validation/android-build160.json').read_text())
    reconstruction = json.loads((ROOT / 'validation/source-reproduction160.json').read_text())
    assert native['passed'] and reconstruction['passed']
    prepared = reconstruction['preparedEngineSources']
    assert set(prepared) == set(baseline_prepared), 'Unexpected prepared engine inventory change'
    allowed_engine = {'web/campaign_ai.h','web/campaign_requests112.h'}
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
    required = {'android-build160.json','android-package160.json','source-reproduction160.json','signed-package160.json',
                'ai-depletion160.json','native-retained160.json','import-generation160.json',
                'observer-ui160.json','replay-ui160.json','replay-controls160.json','java-ui160.json','protocol160.json','space160.json','space-mission160.json'}
    present = {p.name for p in (ROOT / 'validation').glob('*160.json')}
    assert required <= present, 'Missing reports: ' + repr(required - present)
    for path in sorted((ROOT / 'validation').glob('*160.json')):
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
    observer_ui=json.loads((ROOT/'validation/observer-ui160.json').read_text())
    assert observer_ui['results']['ObserverRoster160Test']['passed'],'Missing capped observer roster regression checks'
    package = json.loads((ROOT / 'build-native/offline-apk/package-report.json').read_text())
    packaging = json.loads((ROOT/'validation/android-package160.json').read_text())
    assert packaging['packageReportSha256'] == sha(ROOT/'build-native/offline-apk/package-report.json')
    assert packaging['unsignedApkSha256'] == package['apkSha256'] and packaging['inputsStableDuringPackaging']
    signed = json.loads((ROOT / 'validation/signed-package160.json').read_text())
    assert package['versionName'] == '1.8.18' and package['versionCode'] == 160
    assert package['applicationId']=='org.openbw.androidtest','Application identity changed'
    assert signed['apkSha256'] == sha(args.apk)
    assert signed['passed'] and signed['version']=='1.8.18' and signed['versionCode']==160,'Incorrect signed release version'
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
    source.update(('BUILD-1.8.18.txt', 'VALIDATION.md'))
    source.discard('NATIVE-BUILD.json')
    source = {n for n in source if (ROOT / n).is_file() and '__pycache__' not in Path(n).parts
              and not n.endswith(('.pyc', '.orig', '.rej'))}
    assert old - {'NATIVE-BUILD.json'} <= source, 'Historical source inventory was removed'
    for name in source:
        path = Path(name)
        assert not (ROOT/path).is_symlink() and (ROOT/path).resolve().is_relative_to(ROOT.resolve()), 'External or symlinked archive input: '+name
        assert not any(part in ('.tools', 'build-native', 'dist', 'signing', 'signing-private', 'private-data160') for part in path.parts)
        assert path.suffix.lower() not in ('.p12', '.pfx', '.pkcs12', '.jks', '.keystore', '.key')
        if path.suffix.lower() == '.mpq':
            assert name in fixture_mpqs and sha(ROOT / name) == fixture_mpqs[name], 'Unexpected game archive: ' + name
    manifest = {
        'projectName': 'StarDroid', 'version': '1.8.18', 'versionCode': 160,
        'status': 'Signed Android build', 'buildDate': datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'ndk': 'r27d', 'api': 26, 'targetApi': 35, 'nativeEngineRebuilt': True,
        'nativeEngineVersion': 'StarDroid-1.8.18', 'nativeSimulationVersion': 160,
        'nearbyProtocolBuild': 160, 'multiplayerProtocolBuild': 160, 'saveSchema': 24, 'readableSaveSchemas': {'minimum': 1, 'maximum': 24},
        'baseSourceSha256': sha(args.base_source), 'applicationChangesFrom1817': changed_app, 'newApplicationSources': sorted(allowed_new_app), 'preparedEngineChanges': sorted(changed_engine),
        'nativeChanges': 'Original skirmish AI recovers minerals and gas after depletion, preserves construction through one paid local builder when needed, and retries nearby invalid unstarted Probe placements; stock attack scripts stay authoritative. Replay and observer menu/results corrections, capped Observer roster rows, versioned required graphics-data refresh. Simulation/wireless compatibility160; save schema24 retains older save readers. Zoomed-out rendering prototypes are test-only; the production renderer is unchanged.',
        'apk': signed, 'apkSigningEntries': signing_entries, 'nativeLibraries': native['libraries'], 'validation': reports,
        'nativeReconstructionReceipt': 'validation/source-reproduction160.json',
        'androidBuildReceipt': 'validation/android-build160.json',
        'preparedEngineSources': reconstruction['preparedEngineSources'],
        'sources': {n: sha(ROOT / n) for n in sorted(source)},
        'limitations': ['No physical Android or live wireless multiplayer test',
                        'No full retail campaign playthrough', 'Offline packaging; Android lint not run',
                        'Replay UI uses original retail BINs and representative converted-raster fixtures, not the reporter exact imported pack',
                        'HD performance probes use explicitly labeled surrogate texels; no phone FPS or full retail HD-art claim']}
    (ROOT / 'NATIVE-BUILD.json').write_text(json.dumps(manifest, indent=2) + '\n')
    manifest_digest = sha(ROOT/'NATIVE-BUILD.json')
    source.add('NATIVE-BUILD.json')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for name in sorted(source):
            archive.write(ROOT / name, 'StarDroid-1.8.18/' + name)
    with zipfile.ZipFile(args.output) as archive:
        assert archive.testzip() is None and len(archive.namelist()) == len(source)
        for name,digest in {**manifest['sources'],'NATIVE-BUILD.json':manifest_digest}.items():
            assert hashlib.sha256(archive.read('StarDroid-1.8.18/'+name)).hexdigest() == digest, 'Archive changed during creation: '+name
    (args.output.parent / 'SHA256SUMS.txt').write_text('\n'.join(
        sha(p) + '  ' + p.name for p in (args.apk, args.output)) + '\n')
    print(json.dumps({'passed': True, 'sourceFiles': len(source), 'reports': len(reports),
                      'apkSha256': sha(args.apk), 'sourceSha256': sha(args.output)}))

if __name__ == '__main__':
    main()
