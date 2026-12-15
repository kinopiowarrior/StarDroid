#!/usr/bin/env python3
"""Seal StarDroid 1.9.9 only after current source-bound tests, package and signature checks."""
from pathlib import Path,PurePosixPath
import argparse,datetime,hashlib,json,re,zipfile
ROOT=Path(__file__).resolve().parents[1];VERSION,CODE='1.9.9',190
BASE_SHA='bab1f53d81bf853112347484bf16f62a684d9b0876c3526d21e3d3913bb50232'
CERT='40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
# Explicitly reviewed import paths; all other production source must match 1.9.8.
REQUIRED=('casc-import199.json','casc-baseline199.json','folder-import199.json','retained-import199.json','archive-regression199.json',
 'normal199-review.json','normal199-android-build.json',
 'normal199-native.json','normal199-android-package.json','normal199-signed-package.json')
NATIVE_LIBRARIES={'native-libs/'+abi+'/'+name for abi in ('arm64-v8a','x86_64')
 for name in ('libopenbw.so','libsmacker.so','libstardroid_archive.so')}
REVIEWED_PRODUCTION_INPUTS={'native/remastered/casc_import.cpp',
 'app/src/main/java/org/openbw/androidtest/MainActivity.java',
 'app/src/main/java/org/openbw/androidtest/ArchiveImports.java',
 'app/src/main/java/org/openbw/androidtest/RemasteredDocuments.java',
 'app/src/main/java/org/openbw/androidtest/GameFolderDocuments199.java',
 'app/src/main/assets/native/ui-languages.tsv'}
FOCUSED_GATES=('casc-import199.json','folder-import199.json','retained-import199.json','archive-regression199.json')
ALLOWED_EXISTING={'README.md','VALIDATION.md','docs/PLAYER-GUIDE.md',
 'app/build.gradle','app/src/main/AndroidManifest.xml',*REVIEWED_PRODUCTION_INPUTS,*NATIVE_LIBRARIES}
ALLOWED_NEW_APP={'app/src/main/java/org/openbw/androidtest/GameFolderDocuments199.java'}
ALLOWED_NEW_NATIVE=set()
ALLOWED_NEW_RELEASE={'docs/CHANGES-1.9.9.md','scripts/build_native_normal199.py',
 'scripts/package_normal199.py','scripts/sign_normal199.py','scripts/seal_normal199.py',
 'tests/casc_precedence199.cpp','tests/run_casc_import199.py','tests/run_casc_baseline199.py',
 'tests/run_retained_import199.py','tests/run_archive_regression199.py',
 'tests/run_folder_import199.py','tests/FolderImport199Harness.java.in',
 'tests/run_normal199_review.py',*{'validation/'+name for name in REQUIRED}}
def digest(b):return hashlib.sha256(b).hexdigest()
def sha(p):return digest(Path(p).read_bytes())
def load(n):return json.loads((ROOT/n).read_text())
def inventory(z,prefix=''):
 assert z.testzip()is None and len(z.namelist())==len(set(z.namelist()))
 result={}
 for full in z.namelist():
  assert full.startswith(prefix);n=full[len(prefix):]
  if not n or n.endswith('/'):continue
  p=PurePosixPath(n);assert not p.is_absolute()and'..'not in p.parts and'\\'not in n
  result[n]=digest(z.read(full))
 return result

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--baseline-source',type=Path,required=True);p.add_argument('--directory',type=Path,required=True);a=p.parse_args();out=a.directory.resolve();out.mkdir(parents=True,exist_ok=True)
 baseline_sha=sha(a.baseline_source);assert baseline_sha==BASE_SHA
 with zipfile.ZipFile(a.baseline_source)as z:old=inventory(z,'StarDroid-1.9.8/')
 for name,pattern,expected in (
 ('native/replay.h',r'ENGINE\s*=\s*(\d+)',174),('native/save_state.h',r'uint64_t\s+version\s*=\s*(\d+)',28),
 ('app/src/main/java/org/openbw/androidtest/NearbyProtocol.java',r'BUILD\s*=\s*(\d+)',174),
 ('app/src/main/java/org/openbw/androidtest/RoomProtocol.java',r'BUILD\s*=\s*(\d+)',174),
 ('app/src/main/java/org/openbw/androidtest/ImportGeneration160.java',r'REQUIRED_REVISION\s*=\s*(\d+)',2)):
  assert int(re.search(pattern,(ROOT/name).read_text())[1])==expected
 reports={n:load('validation/'+n)for n in REQUIRED}
 for n,d in reports.items():
  assert d.get('passed')is True,'Failed gate: '+n
  sources=d.get('sourceSha256');assert isinstance(sources,dict)and sources,'Gate not source-bound: '+n
  for f,h in sources.items():
   path=PurePosixPath(f);assert not path.is_absolute()and'..'not in path.parts
   assert sha(ROOT/f)==h,'Changed validation input: '+f+' ('+n+')'
  for flag in ('sourceUnchanged','sourceUnchangedDuringRun','sourceStableDuringRun','sourcesUnchangedDuringRun','originalInputsUnchangedDuringRun','inputsStableDuringPackaging','sourceStableDuringBuild','inputsStableDuringRun','inputsUnchangedDuringExecution'):
   if flag in d:assert d[flag]is True,'Unstable gate: '+n
 assert REVIEWED_PRODUCTION_INPUTS,'Import review is not finalized'
 covered=set().union(*(set(reports[n]['sourceSha256']) for n in FOCUSED_GATES))
 assert REVIEWED_PRODUCTION_INPUTS<=covered,'Import checks omit reviewed production inputs'
 assert REVIEWED_PRODUCTION_INPUTS<=set(reports['normal199-review.json']['sourceSha256']),'Independent review omits production inputs'
 package,signed,native=(reports[n]for n in ('normal199-android-package.json','normal199-signed-package.json','normal199-native.json'))
 assert package['inputsStableDuringPackaging']and package['baselineSourceSha256']==baseline_sha
 assert signed['payloadUnchanged']and signed['v2']and signed['v3']and signed['alignment16KiB']and signed['elfLoadSegmentAlignment16KiB']
 assert(signed['version'],signed['versionCode'],signed['certificateSha256'])==(VERSION,CODE,CERT)
 assert signed['applicationId']=='org.openbw.androidtest'
 apk=out/('StarDroid-'+VERSION+'.apk');assert sha(apk)==signed['apkSha256']and apk.stat().st_size==signed['apkBytes']
 assert package['nativeReceiptSha256']==sha(ROOT/'validation/normal199-native.json')
 assert signed['packageReceiptSha256']==sha(ROOT/'validation/normal199-android-package.json')
 assert native['nativeBuildReceiptSha256']==sha(ROOT/native['nativeBuildReceipt'])==package['nativeBuildReceiptSha256']
 assert native['baselineSourceSha256']==baseline_sha
 assert package['unsignedApkSha256']==signed['unsignedApkSha256']
 assert sha(ROOT/'build-native/offline-apk/package-report.json')==package['packageReportSha256']
 with zipfile.ZipFile(apk)as z:payload=inventory(z)
 assert payload=={n:v['sha256']for n,v in package['unsignedPayload'].items()}
 assert{n for n in payload if n.lower().endswith(('.scm','.scx'))}=={'assets/native/weave.scx'}
 for n,h in package['nativeLibraries'].items():assert sha(ROOT/n)==h==payload['lib/'+n.removeprefix('native-libs/')]
 for n in ('RoomMatch','RoomSnapshot','RoomProtocol','NearbyProtocol','NativeNearby','LocalTransport'):
  path='app/src/main/java/org/openbw/androidtest/'+n+'.java';assert sha(ROOT/path)==old[path],'Existing local network path changed'
 names=set(old)
 for folder in ('app','native','native-libs','vendor','third_party','patches','scripts','tests','validation','docs'):
  names.update(p.relative_to(ROOT).as_posix()for p in(ROOT/folder).rglob('*')if p.is_file()and'__pycache__'not in p.parts and p.suffix!='.pyc')
 names.add('BUILD-'+VERSION+'.txt');names.discard('NATIVE-BUILD.json');files={}
 for n in sorted(names):
  p=ROOT/n;assert p.is_file()and not p.is_symlink()
  assert not any(part.startswith('private')or part in('.tools','build-native','signing','dist')for part in PurePosixPath(n).parts[:-1])
  if n.startswith('app/') and n not in old:assert n in ALLOWED_NEW_APP,'Unreviewed new app file: '+n
  assert p.suffix.lower()not in('.jks','.keystore','.p12','.pem','.key','.apk','.sav','.rep')
  if p.suffix.lower()=='.mpq':assert n.startswith('tests/fixtures/content128/')and old.get(n)==sha(p)
  if p.suffix.lower() in ('.chk','.scm','.scx'):assert old.get(n)==sha(p),'Unexpected new game map in source: '+n
  files[n]=sha(p)
 changed=sorted(n for n,h in files.items()if old.get(n)!=h)
 production_changed={n for n in changed if n.startswith(('app/','native/','native-libs/','patches/','vendor/','third_party/'))or n=='scripts/prepare_native.py'}
 assert production_changed<=ALLOWED_EXISTING|ALLOWED_NEW_APP|ALLOWED_NEW_NATIVE,'Unexpected production edits'
 assert REVIEWED_PRODUCTION_INPUTS<=production_changed,'Import correction is missing'
 for n in changed:assert n not in old or n in ALLOWED_EXISTING,'Unreviewed existing source edit: '+n
 for n in changed:
  if n in old or n in ALLOWED_NEW_APP or n in ALLOWED_NEW_NATIVE or n=='BUILD-'+VERSION+'.txt':continue
  assert n in ALLOWED_NEW_RELEASE,'Unexpected new file: '+n
 removed=sorted(set(old)-set(files)-{'NATIVE-BUILD.json'});assert not removed
 inherited={n:h for n,h in old.items()if n.startswith('validation/')};assert all(sha(ROOT/n)==h for n,h in inherited.items()),'Historical receipt changed'
 limitations=['No physical Android import was performed.','Focused host import checks do not replace physical Android document-provider testing.','The exact reported RAR was unavailable; recovered official data did not reproduce that conflict on the baseline. Native order-conflict tests use a mocked CASC API; their aliases may not be reachable through the current CASC implementation.', 'Original game data and imported graphics are not bundled.','Android lint was not run. No 32-bit ABI was added.']
 assert native['rebuiltNative'] and not native['reusedNative'] and not native['nativeSourcesUnchanged']
 assert native['baselineArchiveVerified']
 assert reports['normal199-android-build.json']['libraries']==native['nativeLibraries']
 method='Both Android ABIs rebuilt from frozen source reproduced from shipped archives and patches; all compiled inputs and libraries verified.'
 manifest=dict(projectName='StarDroid',version=VERSION,versionCode=CODE,buildDate=datetime.datetime.now(datetime.timezone.utc).isoformat(),baseSourceSha256=baseline_sha,previousVersionCode=189,published191SourceSha256='d72dfd57aa4816edb7a1fbea5ba5b2037b87cc5ac2d0862515a9e4aa87bc05de',
  nativeSimulationVersion=174,nearbyProtocolBuild=174,multiplayerProtocolBuild=174,saveSchema=28,readableSaveSchemas={'minimum':1,'maximum':28},apk=signed,
  nativeLibraries=package['nativeLibraries'],nativeLibraryMethod=method,validation={'validation/'+n:sha(ROOT/'validation'/n)for n in REQUIRED},
  inheritedValidation=inherited,preparedEngineSources=native['preparedEngineSources'],changedFiles=changed,changedProductionFiles=sorted(production_changed),removedFiles=removed,sources=files,limitations=limitations)
 (ROOT/'NATIVE-BUILD.json').write_text(json.dumps(manifest,indent=2)+'\n');files['NATIVE-BUILD.json']=sha(ROOT/'NATIVE-BUILD.json')
 source=out/('StarDroid-'+VERSION+'-source.zip')
 with zipfile.ZipFile(source,'w',zipfile.ZIP_DEFLATED,compresslevel=6)as z:
  for n in sorted(files):z.write(ROOT/n,'StarDroid-'+VERSION+'/'+n)
 with zipfile.ZipFile(source)as z:assert inventory(z,'StarDroid-'+VERSION+'/')==files
 report=dict(passed=True,version=VERSION,build=CODE,apkSha256=sha(apk),sourceSha256=sha(source),certificateSha256=CERT,sourceFiles=len(files),changedFiles=changed,changedProductionFiles=sorted(production_changed),removedFiles=removed,
  validation=manifest['validation'],inheritedValidation=inherited,nativeLibrariesByteIdenticalToBaseline=native['nativeLibrariesByteIdenticalToBaseline'],physicalDeviceTested=False,limitations=limitations)
 result=out/('StarDroid-'+VERSION+'-validation.json');result.write_text(json.dumps(report,indent=2)+'\n')
 sums=out/('StarDroid-'+VERSION+'-SHA256SUMS.txt');sums.write_text(''.join(sha(p)+'  '+p.name+'\n'for p in(apk,source,result)))
 print(json.dumps({'passed':True,'sourceFiles':len(files),'changedFiles':changed,'artifacts':[{'name':p.name,'sha256':sha(p),'bytes':p.stat().st_size}for p in(apk,source,result,sums)]}))
if __name__=='__main__':main()
