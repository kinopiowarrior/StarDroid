#!/usr/bin/env python3
"""Seal the UI-only 1.8.25 release against its exact delivered baseline."""
from pathlib import Path
import argparse,datetime,hashlib,json,zipfile

ROOT=Path(__file__).resolve().parents[1]
BASE_SHA='ddfb8447cd569b7f8076652df780dc006ca68cf1ab666f9615d4467c4662a759'
PREFIX='app/src/main/java/org/openbw/androidtest/'
CHANGED_UI={PREFIX+'NativeResults.java'}
NEW_UI={PREFIX+'ResultsPanel167.java'}
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def load(name):return json.loads((ROOT/name).read_text())
def source_bindings(value,label):
    if isinstance(value,list):
        for v in value:source_bindings(v,label)
    elif isinstance(value,dict):
        for k,v in value.items():
            if k.lower().startswith('baseline'):continue
            if isinstance(v,str) and len(v)==64 and all(c in '0123456789abcdef' for c in v):
                p=Path(k)
                if not p.is_absolute() and p.parts and p.parts[0] in ('app','native','native-libs','patches','vendor','third_party','scripts','tests','docs'):
                    assert (ROOT/p).is_file() and sha(ROOT/p)==v,'Stale source binding in '+label+': '+k
            elif isinstance(v,(dict,list)):source_bindings(v,label)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for n in ('base-source','apk','output'):parser.add_argument('--'+n,type=Path,required=True)
    a=parser.parse_args()
    assert len({p.resolve() for p in (a.base_source,a.apk,a.output)})==3
    assert a.output.parent.resolve()!=a.base_source.parent.resolve()
    assert sha(a.base_source)==BASE_SHA,'Unexpected baseline source archive'
    with zipfile.ZipFile(a.base_source) as z:
        prefix='StarDroid-1.8.24/'
        old={n[len(prefix):] for n in z.namelist() if n.startswith(prefix) and not n.endswith('/')}
        baseline=json.loads(z.read(prefix+'NATIVE-BUILD.json'))
        old_hashes={n:hashlib.sha256(z.read(prefix+n)).hexdigest() for n in old}
    allowed=CHANGED_UI|{'app/build.gradle','NATIVE-BUILD.json','VALIDATION.md'}
    for n,d in old_hashes.items():
        assert (ROOT/n).is_file(),'Historical file removed: '+n
        if n not in allowed:assert sha(ROOT/n)==d,'Unrelated historical file changed: '+n
    old_app={n for n in old if n.startswith('app/')}
    current_app={str(p.relative_to(ROOT)) for p in (ROOT/'app').rglob('*') if p.is_file()}
    assert old_app<=current_app and current_app-old_app==NEW_UI,'Unexpected application inventory change'
    changed={n for n in old_app if sha(ROOT/n)!=old_hashes[n]}
    assert changed<=CHANGED_UI|{'app/build.gradle'}
    assert CHANGED_UI<=changed,'Expected results fix missing'
    native=load('validation/native-reuse167.json')
    assert native['passed'] and native['build']==167 and native['baselineSourceSha256']==BASE_SHA
    assert native['nativeRebuilt'] is False and native['nativeLibrariesReused'] is True
    assert native['libraries']==baseline['nativeLibraries']
    native_folders=('native','native-libs','patches','vendor','third_party')
    native_expected={n for n in old if n.split('/')[0] in native_folders}
    native_current={str(p.relative_to(ROOT)) for f in native_folders for p in (ROOT/f).rglob('*')
                    if p.is_file() and '__pycache__' not in p.parts}
    assert native_current==native_expected,'Native source inventory changed'
    assert set(native['sourceSha256'])==native_expected|{'scripts/verify_native_reuse167.py'}
    for n,d in native['sourceSha256'].items():assert sha(ROOT/n)==d,'Native source changed: '+n

    required={'native-reuse167.json','android-package167.json','signed-package167.json',
              'results-ui167.json','independent-review167.json'}
    found={p.name for p in (ROOT/'validation').glob('*167.json')}
    assert required<=found,'Missing reports: '+repr(required-found)
    reports={}
    for name in sorted(found):
        rel='validation/'+name;r=load(rel)
        assert r.get('passed') is True and r.get('build',r.get('versionCode'))==167,'Invalid report: '+name
        for key in ('baselineSourceSha256','baselineArchiveSha256'):
            if key in r:assert r[key]==BASE_SHA,'Wrong baseline in '+name
        source_bindings(r,name)
        if 'sourceSha256' in r:
            assert isinstance(r['sourceSha256'],dict) and r['sourceSha256'],'Empty source binding: '+name
            for source_name,digest in r['sourceSha256'].items():
                p=ROOT/source_name
                assert not Path(source_name).is_absolute() and p.resolve().is_relative_to(ROOT.resolve())
                assert p.is_file() and sha(p)==digest,'Stale complete source binding in '+name+': '+source_name
        reports[rel]=sha(ROOT/rel)
    visual=load('validation/results-ui167.json')
    assert CHANGED_UI|NEW_UI <= set(visual['sourceSha256']),'Results test omitted production input'
    assert visual['sourceStableDuringRun'] is True
    assert visual['results']['before']['violations']>0,'Baseline results-frame defect was not reproduced'
    fixed=visual['results']['fixed']
    assert visual['results']['before']['cases']>=30
    assert fixed['cases']>=32 and fixed['violations']==0 and fixed['alphaViolations']==0
    for metric in ('protectedPixels','glassPixels','holes','darkFramePixels','helperPixels',
                   'cornerChecks','sourceImmutabilityChecks','composedCornerCases',
                   'composedCornerPixels','shortPanelChecks','cornerHoleChecks',
                   'tabRailChecks','tabOpeningChecks','bottomCornerPixels','adapterChecks',
                   'joinedFrameChecks','fallbackChecks','cacheChecks','notchExteriorPixels'):
        assert fixed[metric]>0,'Missing results regression coverage: '+metric
    capture_root=ROOT/'build-native/results167'
    assert len(visual['captures'])>=48
    for n,d in visual['captures'].items():
        p=capture_root/n
        assert p.resolve().is_relative_to(capture_root.resolve()) and p.is_file() and sha(p)==d,'Stale results capture: '+n
    assert visual['originalAssetsSha256'],'Missing original Classic art evidence'
    for n,d in visual['originalAssetsSha256'].items():
        p=capture_root/'private/assets'/n
        assert p.resolve().is_relative_to((capture_root/'private/assets').resolve()) and p.is_file() and sha(p)==d,'Changed private Classic fixture: '+n
    review=load('validation/independent-review167.json')
    assert review['unresolvedFindings']==[] and review['checks'],'Independent review incomplete'
    assert CHANGED_UI|NEW_UI<=set(review['sourceSha256']),'Review omitted changed production'
    assert 'validation/results-ui167.json' in review['regressionReports']
    for n,d in review['regressionReports'].items():assert n in reports and reports[n]==d,'Stale reviewed report: '+n

    package=load('validation/android-package167.json')
    expected={str(p.relative_to(ROOT)) for f in ('app','native-libs') for p in (ROOT/f).rglob('*') if p.is_file()}
    assert set(package['sourceSha256'])==expected|{'scripts/package_android_offline.py','scripts/package_release167.py'}
    assert package['inputsStableDuringPackaging']
    internal=load('build-native/offline-apk/package-report.json')
    assert internal['passed'] and internal['applicationId']=='org.openbw.androidtest'
    assert internal['versionName']=='1.8.25' and internal['versionCode']==167
    assert package['packageReportSha256']==sha(ROOT/'build-native/offline-apk/package-report.json')
    assert package['unsignedApkSha256']==internal['apkSha256']==sha(ROOT/'build-native/offline-apk/aligned-unsigned.apk')
    expected_java={str(p.relative_to(ROOT)) for p in (ROOT/'app/src/main/java').rglob('*.java')}
    assert set(internal['javaSources'])==expected_java
    for n,d in internal['javaSources'].items():assert sha(ROOT/n)==d,'Stale Java compilation'
    signed=load('validation/signed-package167.json')
    assert signed['version']=='1.8.25' and signed['versionCode']==167
    assert signed['apkSha256']==sha(a.apk) and signed['bytes']==a.apk.stat().st_size
    cert=baseline['apk']['certificateSha256'];assert signed['certificateSha256']==cert
    assert all(signed[k] for k in ('zipAlignment16KB','elfLoadSegmentAlignment16KB','packagedNativeBytesMatch','signedPayloadMatchesUnsigned','manifestVerified'))
    ver=signed['signatureVerification'];assert 'Verifies' in ver and 'Number of signers: 1' in ver
    assert 'Signer #1 certificate SHA-256 digest: '+cert in ver
    for i in (2,3):assert f'Verified using v{i} scheme (APK Signature Scheme v{i}): true' in ver
    for n,d in signed['inputReceiptsSha256'].items():assert reports[n]==d,'Stale signing input receipt'
    with zipfile.ZipFile(a.apk) as z:
        assert z.testzip() is None and len(z.namelist())==len(set(z.namelist()))
        assert set(z.namelist())==set(package['unsignedPayload']),'APK payload inventory changed'
        for n,r in package['unsignedPayload'].items():
            b=z.read(n);assert len(b)==r['bytes'] and hashlib.sha256(b).hexdigest()==r['sha256'],'APK payload changed: '+n
        for n,d in native['libraries'].items():
            assert hashlib.sha256(z.read('lib/'+n.removeprefix('native-libs/'))).hexdigest()==d

    source=set(old)
    for f in ('app','scripts','tests','validation','docs'):
        source.update(str(p.relative_to(ROOT)) for p in (ROOT/f).rglob('*') if p.is_file()
                      and '__pycache__' not in p.parts and p.suffix!='.pyc')
    source.update({'BUILD-1.8.25.txt','VALIDATION.md'})
    source.discard('NATIVE-BUILD.json')
    assert old-{'NATIVE-BUILD.json'}<=source
    for n in source:
        p=ROOT/n
        assert p.is_file() and not p.is_symlink() and p.resolve().is_relative_to(ROOT.resolve())
        assert not any(s in ('.tools','build-native','private167','signing','private','dist') for s in Path(n).parts)
        assert p.suffix.lower() not in ('.p12','.pfx','.pkcs12','.jks','.keystore','.key','.apk')
        if p.suffix.lower() in ('.mpq','.scm','.scx'):
            assert n in old_hashes and sha(p)==old_hashes[n],'Unexpected new game data: '+n
    manifest={'projectName':'StarDroid','version':'1.8.25','versionCode':167,
              'status':'Signed Android build','buildDate':datetime.datetime.now(datetime.timezone.utc).isoformat(),
              'ndk':baseline['ndk'],'api':baseline['api'],'targetApi':35,'nativeEngineRebuilt':False,
              'nativeEngineVersion':baseline['nativeEngineVersion'],'nativeSimulationVersion':161,
              'nearbyProtocolBuild':161,'multiplayerProtocolBuild':161,'saveSchema':25,
              'readableSaveSchemas':baseline['readableSaveSchemas'],'baseSourceSha256':BASE_SHA,
              'applicationChangesFrom1824':sorted(changed),'newApplicationSources':sorted(NEW_UI),
              'nativeChanges':'None. Reused six verified 1.8.24 native libraries; results UI only.',
              'apk':signed,'nativeLibraries':native['libraries'],'validation':reports,
              'nativeReuseReceipt':'validation/native-reuse167.json',
              'preparedEngineSources':baseline['preparedEngineSources'],
              'sources':{n:sha(ROOT/n) for n in sorted(source)},
              'limitations':['No physical Android test.','Offline Java/DEX/resource packaging; Android lint not run.',
                             'Visual contract tests use controlled fixtures, not every imported retail art pack.']}
    (ROOT/'NATIVE-BUILD.json').write_text(json.dumps(manifest,indent=2)+'\n')
    hashes={**manifest['sources'],'NATIVE-BUILD.json':sha(ROOT/'NATIVE-BUILD.json')};source.add('NATIVE-BUILD.json')
    a.output.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(a.output,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for n in sorted(source):z.write(ROOT/n,'StarDroid-1.8.25/'+n)
    with zipfile.ZipFile(a.output) as z:
        assert z.testzip() is None and len(z.namelist())==len(source)
        for n,d in hashes.items():assert hashlib.sha256(z.read('StarDroid-1.8.25/'+n)).hexdigest()==d
    (a.output.parent/'SHA256SUMS.txt').write_text(''.join(sha(p)+'  '+p.name+'\n' for p in (a.apk,a.output)))
    print(json.dumps({'passed':True,'sourceFiles':len(source),'reports':len(reports),
                      'apkSha256':sha(a.apk),'sourceSha256':sha(a.output)}))
if __name__=='__main__':main()
