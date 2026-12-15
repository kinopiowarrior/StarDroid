#!/usr/bin/env python3
"""Seal release168 after genuine-art, EUD, legacy, source and APK validation."""
from pathlib import Path
import argparse,datetime,hashlib,json,zipfile
ROOT=Path(__file__).resolve().parents[1]
BASE_SHA='a392420bef2cee459c863738b21b754be9bd76a2bfbeee92c8f998bffdaf02a6'
JAVA='app/src/main/java/org/openbw/androidtest/'
APP_CHANGED={JAVA+n+'.java' for n in ('NativeResults','ResultsPanel167','NearbyProtocol','RoomProtocol')}|{'app/build.gradle'}
NATIVE_CHANGED={'native/multiplayer.h','native/replay.h','native/save_state.h'}
ENGINE_CHANGED={'actions.h','bwgame.h','eud_memory95.h','eud_unit95.h','web/campaign_ai.h','web/eud_restore95.h','web/eud_session97.h'}
LIBRARIES={'native-libs/'+abi+'/'+name for abi in ('arm64-v8a','x86_64') for name in ('libopenbw.so','libsmacker.so','libstardroid_archive.so')}
REQUIRED={'android-build168.json','source-reproduction168.json','android-package168.json','signed-package168.json','results-ui168.json','protocol168.json','poker168.json','eud-orders168.json','eud-capability168.json','eud-legacy168.json','independent-review168.json'}
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def load(p):return json.loads((ROOT/p).read_text())
def bindings(value,label):
 if isinstance(value,list):
  for x in value:bindings(x,label)
 elif isinstance(value,dict):
  for key,x in value.items():
   if key.lower().startswith('baseline') or key=='stagedSourceSha256':continue
   if isinstance(x,str) and len(x)==64 and all(c in '0123456789abcdef' for c in x):
    p=Path(key);p=p if p.is_absolute() else ROOT/p
    production=not Path(key).is_absolute() and bool(Path(key).parts) and Path(key).parts[0] in ('app','native','native-engine','native-libs','patches','vendor','third_party','scripts','tests','docs')
    if production or Path(key).is_absolute():assert p.is_file() and sha(p)==x,'Stale binding '+label+': '+key
   elif isinstance(x,(dict,list)):bindings(x,label)
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ('base-source','apk','output','hd-data'):p.add_argument('--'+n,type=Path,required=True)
 a=p.parse_args();assert len({x.resolve() for x in (a.base_source,a.apk,a.output)})==3
 assert a.output.parent.resolve()!=a.base_source.parent.resolve(),'Cannot overwrite baseline deliverables'
 assert sha(a.base_source)==BASE_SHA,'Wrong delivered167 baseline'
 with zipfile.ZipFile(a.base_source) as z:
  prefix='StarDroid-1.8.25/';old={n[len(prefix):]:hashlib.sha256(z.read(n)).hexdigest() for n in z.namelist() if n.startswith(prefix) and not n.endswith('/')}
  base=json.loads(z.read(prefix+'NATIVE-BUILD.json'))
 allowed=APP_CHANGED|NATIVE_CHANGED|LIBRARIES|{'scripts/prepare_native.py','NATIVE-BUILD.json','VALIDATION.md'}
 for n,d in old.items():
  assert (ROOT/n).is_file(),'Historical source removed: '+n
  if n not in allowed:assert sha(ROOT/n)==d,'Unrelated historical source changed: '+n
 current_app={str(p.relative_to(ROOT)) for p in (ROOT/'app').rglob('*') if p.is_file()}
 assert current_app=={n for n in old if n.startswith('app/')},'Unexpected app source inventory'
 assert {n for n in current_app if sha(ROOT/n)!=old[n]}==APP_CHANGED,'Expected application changes missing or extra'
 assert {str(p.relative_to(ROOT)) for p in (ROOT/'native').rglob('*') if p.is_file()}=={n for n in old if n.startswith('native/')},'Unexpected native source additions'
 assert {str(p.relative_to(ROOT)) for p in (ROOT/'native-libs').rglob('*.so')}==LIBRARIES
 assert {str(p.relative_to(ROOT)) for p in (ROOT/'patches').glob('*.patch')}=={n for n in old if n.startswith('patches/') and n.endswith('.patch')}|{'patches/native-eud168.patch'}
 found={p.name for p in (ROOT/'validation').glob('*168.json')};assert REQUIRED<=found,'Missing current validation: '+repr(REQUIRED-found)
 reports={}
 for name in sorted(found):
  r=load('validation/'+name);ok=r.get('validationPassed') if name=='poker168.json' else r.get('passed')
  assert ok is True and r.get('build',r.get('versionCode'))==168,'Invalid current report: '+name
  for key in ('baselineSourceSha256','baselineArchiveSha256'):
   if key in r and isinstance(r[key],str):assert r[key]==BASE_SHA,'Wrong baseline: '+name
  bindings(r,name);reports['validation/'+name]=sha(ROOT/'validation'/name)
 native=load('validation/android-build168.json');repro=load('validation/source-reproduction168.json')
 assert native['sourceStableDuringBuild'] and native['ndk']=='r27d' and native['api']==26
 assert {r['abi'] for r in native['abis']}=={'arm64-v8a','x86_64'} and len(native['abis'])==2
 assert set(native['libraries'])==LIBRARIES
 expected={str(p.relative_to(ROOT)) for f in ('native','native-engine','vendor','third_party','patches') for p in (ROOT/f).rglob('*') if p.is_file()}
 expected.update(('UPSTREAM.json','CAMPAIGN-BUILD.json','scripts/prepare_native.py','scripts/prepare_presentation.py','scripts/prepare_feedback.py','scripts/build_native_engine.py','scripts/build_vpx.py','scripts/build_unrar.py','scripts/build_native168.py'))
 assert set(native['sourceSha256'])==expected,'Native build input inventory mismatch'
 for n,d in native['libraries'].items():assert sha(ROOT/n)==d,'Native library changed after build'
 prepared=repro['preparedEngineSources'];assert repro['sourcesUnchangedDuringReproduction']
 assert set(prepared)==set(base['preparedEngineSources']),'Prepared engine inventory changed'
 assert {n for n in prepared if prepared[n]!=base['preparedEngineSources'][n]}==ENGINE_CHANGED,'Unexpected prepared engine changes'
 for n,d in prepared.items():assert sha(ROOT/'native-engine'/n)==d,'Stale prepared engine'
 for n,d in repro['preparationInputSha256'].items():assert sha(ROOT/n)==d,'Stale reconstruction input'
 assert repro['patches']=={str(p.relative_to(ROOT)):sha(p) for p in sorted((ROOT/'patches').glob('*.patch'))}
 assert repro['generatedSources']=={str(p.relative_to(ROOT)):sha(p) for p in sorted((ROOT/'native/generated').glob('*.cpp'))}
 protocol=load('validation/protocol168.json');assert protocol['acceptedNearby']==protocol['acceptedRoom']==168 and protocol['checks']>=82
 assert 161 in protocol['rejectedNearby'] and 161 in protocol['rejectedRoom']
 visual=load('validation/results-ui168.json');assert visual['sourceStableDuringRun']
 assert {JAVA+'NativeResults.java',JAVA+'ResultsPanel167.java'}<=set(visual['sourceSha256'])
 assert visual['classicAllSixThemesPixelIdenticalTo167'] is True
 assert visual['results']['before']['cases']>=228 and visual['results']['before']['violations']>0
 fixed=visual['results']['fixed'];assert fixed['cases']>=228 and fixed['violations']==0
 for metric in ('protectedPixels','glassPixels','fringePixels'):
  assert fixed[metric]>0,'Missing real-art regression coverage: '+metric
 capture_root=ROOT/'build-native/results168'
 assert len(visual['captures'])>=48
 for n,d in visual['captures'].items():
  p=capture_root/n
  assert p.resolve().is_relative_to(capture_root.resolve()) and p.is_file() and sha(p)==d,'Stale result capture: '+n
 assert visual['originalAssetsSha256'] and visual['retailHdAssetsSha256'],'Missing genuine game artwork evidence'
 for n,d in visual['originalAssetsSha256'].items():
  p=capture_root/'private/assets'/n
  assert p.resolve().is_relative_to((capture_root/'private/assets').resolve()) and p.is_file() and sha(p)==d,'Stale Classic fixture: '+n
 hdroot=(a.hd_data/'hd2').resolve()
 for n,d in visual['retailHdAssetsSha256'].items():
  p=hdroot/n
  assert p.resolve().is_relative_to(hdroot) and p.is_file() and sha(p)==d,'Stale retail HD fixture: '+n
 legacy=load('validation/eud-legacy168.json');assert legacy['sourceStableDuringRun'] and legacy['results']['contexts']==2 and legacy['results']['frames']==1600
 assert legacy['baselineExport']['sourceEngine']==161 and legacy['baselineExport']['schema']==25
 assert legacy['results']['checks']>4000
 legacy_root=ROOT/'build-native/poker168/legacy'
 assert sha(legacy_root/'candidate168')==legacy['compiled']['binarySha256']
 assert sha(legacy_root/'baseline161')==legacy['baselineExport']['binarySha256']
 for n,d in legacy['artifactsSha256'].items():
  p=legacy_root/'artifacts'/n
  assert p.resolve().is_relative_to((legacy_root/'artifacts').resolve()) and sha(p)==d,'Genuine legacy artifact changed: '+n
 poker=load('validation/poker168.json')
 assert poker['status']=='strict-blocker-confirmed' and poker['mapPlayable'] is False and poker['fullPlaythrough'] is False and poker['errors']==[]
 assert sha(ROOT/'build-native/poker168/final/native-poker168')==poker['binarySha256']
 assert sha(ROOT/'build-native/poker168/final/binary-sources.json')==poker['binarySourceReceiptSha256']
 assert poker['sourcesAndInputsUnchanged'] and poker['originalMap']['modified'] is False and poker['requiresNewMatch']
 assert poker['ordinaryCardInputTested'] is False and poker['roundProgressVerified'] is False and poker['mapSaveReplayContinuationVerified'] is False
 runs={r['name']:r for r in poker['runs']}
 assert set(runs)=={'legacy-gate','classic-wireframes','modern-expanded','classic-expanded'}
 for run in runs.values():
  case=run['summary'];assert run['exitCode']==0 and case['validationPassed'] and case['strict'] and case['recoveredOperations']==0
  assert case['mapPlayable'] is False and case['fullPlaythrough'] is False
 for name in ('modern-expanded','classic-expanded'):
  case=runs[name]['summary'];assert case['firstHandCards']==5 and case['pokerStart'] and case['frames']==576 and case['wireframeProfile']==2
  assert '0x0060BBBC' in case['error']
 assert any('button-set' in x and '77' in x and '37' in x for x in poker['limitations']),'Missing corrected per-unit button-set diagnosis'
 orders=load('validation/eud-orders168.json');assert orders['errors']==[]
 assert sha(ROOT/'build-native/eud-orders168/native-eud-orders168')==orders['binarySha256']
 order=orders['summary'];assert order['passed'] and order['checks']>=2137 and order['columns']==3 and order['exposedEntries']==188
 assert order['atomicRejection'] and order['ordinaryActionSpellConsumers']==3 and order['readonlyNativeHeader'] and order['signedCounters']==2
 assert order['recycledOrderClear'] and order['saveModes']==2 and order['replayFrames']>=960
 capability=load('validation/eud-capability168.json')
 assert sha(ROOT/'build-native/eud-capability168-clang/native-eud-capability168')==capability['binarySha256']
 assert capability['schema']==26 and capability['errors']==[]
 cap=capability['summary'];assert cap['passed'] and cap['schema']==26 and cap['checks']>=101
 assert cap['continuationCases']==4 and cap['continuationFrames']>=256 and cap['invalidFlagCases']>=8
 assert cap['truncatedCases']>=4 and cap['laterFailureCases']>=4 and cap['legacyOverlayRejections']>=2 and cap['oldWorldBytesUnchanged']
 assert '26' in (ROOT/'docs/EUD_CAPABILITY168.md').read_text()
 review=load('validation/independent-review168.json');assert review['unresolvedFindings']==[] and review['checks']
 assert (APP_CHANGED-{'app/build.gradle'}|NATIVE_CHANGED) <= set(review['sourceSha256']),'Review omitted changed production'
 for n,d in review['regressionReports'].items():assert reports.get(n)==d,'Stale reviewed report: '+n
 assert REQUIRED-{'independent-review168.json'} <= {Path(n).name for n in review['regressionReports']}
 package=load('validation/android-package168.json');assert package['inputsStableDuringPackaging']
 expected={str(p.relative_to(ROOT)) for f in ('app','native-libs') for p in (ROOT/f).rglob('*') if p.is_file()}
 assert set(package['sourceSha256'])==expected|{'scripts/package_android_offline.py','scripts/package_release168.py'}
 internal=load('build-native/offline-apk/package-report.json')
 assert internal['passed'] and internal['applicationId']=='org.openbw.androidtest' and internal['versionName']=='1.8.26' and internal['versionCode']==168
 assert package['packageReportSha256']==sha(ROOT/'build-native/offline-apk/package-report.json')
 assert package['unsignedApkSha256']==internal['apkSha256']==sha(ROOT/'build-native/offline-apk/aligned-unsigned.apk')
 assert set(internal['javaSources'])=={str(p.relative_to(ROOT)) for p in (ROOT/'app/src/main/java').rglob('*.java')}
 for n,d in internal['javaSources'].items():assert sha(ROOT/n)==d,'Stale Java compilation'
 signed=load('validation/signed-package168.json');assert signed['version']=='1.8.26' and signed['versionCode']==168
 assert signed['apkSha256']==sha(a.apk) and signed['bytes']==a.apk.stat().st_size
 cert=base['apk']['certificateSha256'];assert signed['certificateSha256']==cert
 assert all(signed[k] for k in ('zipAlignment16KB','elfLoadSegmentAlignment16KB','packagedNativeBytesMatch','signedPayloadMatchesUnsigned','manifestVerified'))
 assert 'Verifies' in signed['signatureVerification'] and 'Number of signers: 1' in signed['signatureVerification']
 assert 'Signer #1 certificate SHA-256 digest: '+cert in signed['signatureVerification']
 for scheme in (2,3):assert f'Verified using v{scheme} scheme (APK Signature Scheme v{scheme}): true' in signed['signatureVerification']
 for n,d in signed['inputReceiptsSha256'].items():assert reports[n]==d,'Stale signing receipt'
 with zipfile.ZipFile(a.apk) as z:
  assert z.testzip() is None and len(z.namelist())==len(set(z.namelist())) and set(z.namelist())==set(package['unsignedPayload'])
  for n,r in package['unsignedPayload'].items():
   b=z.read(n);assert len(b)==r['bytes'] and hashlib.sha256(b).hexdigest()==r['sha256'],'Signed payload changed: '+n
  for n,d in native['libraries'].items():assert hashlib.sha256(z.read('lib/'+n.removeprefix('native-libs/'))).hexdigest()==d
 source=set(old)
 for f in ('app','native','patches','scripts','tests','validation','docs'):
  source.update(str(p.relative_to(ROOT)) for p in (ROOT/f).rglob('*') if p.is_file() and '__pycache__' not in p.parts and p.suffix!='.pyc')
 source.update({'BUILD-1.8.26.txt','VALIDATION.md'});source.discard('NATIVE-BUILD.json')
 for n in source:
  p=ROOT/n;assert p.is_file() and not p.is_symlink() and p.resolve().is_relative_to(ROOT.resolve())
  assert not any(part in ('.tools','build-native','private167','private168','private','signing','dist') for part in Path(n).parts)
  assert p.suffix.lower() not in ('.p12','.pfx','.pkcs12','.jks','.keystore','.key','.apk')
  if p.suffix.lower() in ('.mpq','.scm','.scx','.dds','.rep','.sav'):
   assert n in old and sha(p)==old[n],'New imported/private game data in source archive: '+n
 manifest={'projectName':'StarDroid','version':'1.8.26','versionCode':168,'status':'Signed Android build','buildDate':datetime.datetime.now(datetime.timezone.utc).isoformat(),'ndk':'r27d','api':26,'targetApi':35,'nativeEngineRebuilt':True,'nativeEngineVersion':'StarDroid-1.8.26','nativeSimulationVersion':168,'nearbyProtocolBuild':168,'multiplayerProtocolBuild':168,'saveSchema':26,'readableSaveSchemas':{'minimum':1,'maximum':26},'baseSourceSha256':BASE_SHA,'applicationChangesFrom1825':sorted(APP_CHANGED),'nativeChanges':sorted(NATIVE_CHANGED),'preparedEngineChanges':sorted(ENGINE_CHANGED),'apk':signed,'nativeLibraries':native['libraries'],'validation':reports,'preparedEngineSources':prepared,'sources':{n:sha(ROOT/n) for n in sorted(source)},'limitations':['No physical Android GPU/touch test.','Offline Java/DEX/resource packaging does not run Android lint.','Poker Defense 7.1.4 remains unplayable: tested Modern timing/64-bit wireframes reaches the first five cards, then an unsupported per-unit button-set override at CUnit+0x94 blocks progress; see poker168.json.']}
 (ROOT/'NATIVE-BUILD.json').write_text(json.dumps(manifest,indent=2)+'\n');source.add('NATIVE-BUILD.json')
 hashes={**manifest['sources'],'NATIVE-BUILD.json':sha(ROOT/'NATIVE-BUILD.json')};a.output.parent.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(a.output,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
  for n in sorted(source):z.write(ROOT/n,'StarDroid-1.8.26/'+n)
 with zipfile.ZipFile(a.output) as z:
  assert z.testzip() is None and len(z.namelist())==len(source)
  for n,d in hashes.items():assert hashlib.sha256(z.read('StarDroid-1.8.26/'+n)).hexdigest()==d
 (a.output.parent/'SHA256SUMS.txt').write_text(''.join(sha(p)+'  '+p.name+'\n' for p in (a.apk,a.output)))
 print(json.dumps({'passed':True,'sourceFiles':len(source),'reports':len(reports),'apkSha256':sha(a.apk),'sourceSha256':sha(a.output)}))
if __name__=='__main__':main()
