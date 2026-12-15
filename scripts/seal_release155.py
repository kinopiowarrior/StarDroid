#!/usr/bin/env python3
"""Bind a completed 1.8.13 build and package a source snapshot without local tools/data/keys."""
from pathlib import Path
import argparse,datetime,hashlib,json,zipfile
R=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--base-source',type=Path,required=True);p.add_argument('--apk',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 with zipfile.ZipFile(a.base_source) as z:
  prefix=z.namelist()[0].split('/',1)[0]+'/'
  old={n.split('/',1)[1] for n in z.namelist() if '/' in n and not n.endswith('/')}
  baseline=json.loads(z.read(prefix+'NATIVE-BUILD.json'))
  app_files={n for n in old if n.startswith('app/')}
  current_app={str(f.relative_to(R)) for f in (R/'app').rglob('*') if f.is_file()}
  assert app_files==current_app,'Unexpected application file inventory change'
  app_changed=sorted(n for n in app_files if hashlib.sha256(z.read(prefix+n)).hexdigest()!=sha(R/n))
  assert set(app_changed)=={'app/build.gradle','app/src/main/java/org/openbw/androidtest/NativeGlue.java','app/src/main/java/org/openbw/androidtest/NativeSurface.java'},'Unexpected application change: '+repr(app_changed)
  native_files=[n for n in old if n.startswith(('native/','native-libs/','patches/','vendor/','third_party/')) or n in ('scripts/prepare_native.py','scripts/prepare_feedback.py','scripts/prepare_presentation.py','UPSTREAM.json','CAMPAIGN-BUILD.json')]
  for name in native_files:
   assert hashlib.sha256(z.read(prefix+name)).hexdigest()==sha(R/name),'Native input changed: '+name
  current_native={str(f.relative_to(R)) for folder in ('native','native-libs','patches','vendor','third_party') for f in (R/folder).rglob('*') if f.is_file()}
  assert current_native=={n for n in native_files if n.startswith(('native/','native-libs/','patches/','vendor/','third_party/'))},'Native input inventory changed'

 source=set(old)
 for folder in ('app','native','patches','scripts','tests','validation','docs','native-libs'):
  source.update(str(f.relative_to(R)) for f in (R/folder).rglob('*') if f.is_file() and '__pycache__' not in f.parts)
 source.update(('BUILD-1.8.13.txt','VALIDATION.md'))
 source.discard('NATIVE-BUILD.json')
 source={n for n in source if (R/n).is_file() and '__pycache__' not in Path(n).parts and not n.endswith(('.pyc','.orig','.rej'))}
 for n in source:
  path=Path(n)
  if any(part in ('.tools','build-native','dist','signing','signing-private') for part in path.parts) or path.suffix.lower() in ('.p12','.jks','.keystore'):
   raise RuntimeError('Private/local file in source inventory: '+n)
 reports={}
 expected_reports={'connection-ui155.json','menu-hover155.json','signed-package155.json'}
 assert expected_reports=={f.name for f in (R/'validation').glob('*155.json')},'Missing or unexpected current validation report'
 for file in sorted((R/'validation').glob('*155.json')):
  report=json.loads(file.read_text())
  if report.get('passed') is not True:raise RuntimeError('Regression not passing: '+file.name)
  for key in ('sourceSha256','sha256','sources'):
   values=report.get(key)
   if isinstance(values,dict):
    for name,digest in values.items():
     if isinstance(digest,str) and len(digest)==64 and (R/name).is_file() and sha(R/name)!=digest:raise RuntimeError('Stale report '+file.name+': '+name)
  reports[str(file.relative_to(R))]=sha(file)
 package=json.loads((R/'build-native/offline-apk/package-report.json').read_text())
 signed=json.loads((R/'validation/signed-package155.json').read_text())
 assert signed['apkSha256']==sha(a.apk)
 for name,digest in package['javaSources'].items():assert sha(R/name)==digest
 with zipfile.ZipFile(a.apk) as z:
  for item in package['entries']:assert hashlib.sha256(z.read(item['name'])).hexdigest()==item['sha256']
 native=json.loads((R/'build-native/native-inputs151.json').read_text())
 for name,digest in native.items():assert sha(R/name)==digest
 manifest={'projectName':'StarDroid','version':'1.8.13','versionCode':155,'status':'Signed Android build',
   'buildDate':datetime.datetime.now(datetime.timezone.utc).isoformat(),'ndk':'r27d','api':26,'targetApi':35,
   'nativeEngineRebuilt':False,'nativeEngineVersion':'StarDroid-1.8.9','nativeReuse':{'baseSourceSha256':sha(a.base_source),'verifiedInputFiles':len(native_files),'method':'All native inputs and six packaged libraries equal delivered 1.8.12 source archive byte-for-byte'},'nativeSimulationVersion':151,'nearbyProtocolBuild':151,'multiplayerProtocolBuild':151,'saveSchema':22,
   'baseSourceSha256':sha(a.base_source),'apk':signed,'sources':{n:sha(R/n) for n in sorted(source)},
   'nativeLibraries':{str(f.relative_to(R)):sha(f) for f in sorted((R/'native-libs').rglob('*.so'))},
   'validation':reports,'preparedEngineSources':json.loads((R/'validation/source-reproduction151.json').read_text())['preparedEngineSources'],
   'limitations':['No physical Android or live wireless multiplayer test','No full original campaign playthrough','Host graphics checks use original BIN/PCX, synthetic converted metadata and HD art, and modeled Android density; exact installed phone data is unavailable' ,'Offline packaging; Android lint not run']}
 manifest['applicationChangesFrom1812']=app_changed
 (R/'NATIVE-BUILD.json').write_text(json.dumps(manifest,indent=2)+'\n')
 source.add('NATIVE-BUILD.json');a.output.parent.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(a.output,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
  for n in sorted(source):z.write(R/n,'StarDroid-1.8.13/'+n)
 with zipfile.ZipFile(a.output) as z:
  assert z.testzip() is None
  assert len(z.namelist())==len(source)
 checksum=a.output.parent/'SHA256SUMS.txt';checksum.write_text('\n'.join(sha(f)+'  '+f.name for f in (a.apk,a.output))+'\n')
 print(json.dumps({'passed':True,'sourceFiles':len(source),'reports':len(reports),'sourceBytes':a.output.stat().st_size,'apkBytes':a.apk.stat().st_size,'apkSha256':sha(a.apk),'sourceSha256':sha(a.output)}))
if __name__=='__main__':main()
