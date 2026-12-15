#!/usr/bin/env python3
"""Package Web fix1.9.2 with explicit native rebuild or exact native reuse proof."""
from pathlib import Path, PurePosixPath
import argparse, hashlib, json, subprocess, sys, zipfile
ROOT=Path(__file__).resolve().parents[1]
VERSION,CODE='1.9.2',180
DELIVERED_SHA='7791e360a29c18e412daef21a07d2256065c252b7bcb957ac1a74fc5a27c8f5f'
PUBLISHED_SHA='d72dfd57aa4816edb7a1fbea5ba5b2037b87cc5ac2d0862515a9e4aa87bc05de'
BASE_SHAS={DELIVERED_SHA,PUBLISHED_SHA}
PREFIXES={DELIVERED_SHA:'StarDroid-1.9.2/',PUBLISHED_SHA:'StarDroid-1.9.1/'}
NATIVE_DIRS=('native/','native-libs/','vendor/','third_party/','patches/')
UNCHANGED=('scripts/prepare_native.py','app/src/main/java/org/openbw/androidtest/NativeBridge.java')
NETWORK=('RoomProtocol.java','NearbyProtocol.java','RoomMatch.java','RoomSnapshot.java','NativeNearby.java','LocalTransport.java')
def digest(b):return hashlib.sha256(b).hexdigest()
def sha(p):return digest(Path(p).read_bytes())
def save(name,d):(ROOT/'validation'/name).write_text(json.dumps(d,indent=2)+'\n')
def native_inputs():
 return {p.relative_to(ROOT).as_posix():sha(p) for folder in NATIVE_DIRS for p in sorted((ROOT/folder).rglob('*')) if p.is_file()}
def verify_native(baseline,rebuilt=False):
 baseline_sha=sha(baseline);assert baseline_sha in BASE_SHAS,'Wrong verified baseline';PREFIX=PREFIXES[baseline_sha]
 with zipfile.ZipFile(baseline) as z:
  assert z.testzip() is None and len(z.namelist())==len(set(z.namelist()))
  assert all(n.startswith(PREFIX) and '..' not in PurePosixPath(n).parts for n in z.namelist())
  old={n[len(PREFIX):]:digest(z.read(n)) for n in z.namelist() if not n.endswith('/')}
  original=json.loads(z.read(PREFIX+'NATIVE-BUILD.json'))
  baseline_native={n:h for n,h in old.items() if n.startswith(NATIVE_DIRS)}
  current=native_inputs();assert not(set(baseline_native)-set(current)),'Native input removed'
  assert set(current)-set(baseline_native)<={'patches/native-hd-effects179.patch','patches/native-webfix180.patch'},'Unexpected native file inventory'
  for name in NETWORK:
   path='app/src/main/java/org/openbw/androidtest/'+name
   assert sha(ROOT/path)==old[path],'Network engine changed: '+name
  for p in (ROOT/'app/src/main/java').rglob('*.java'):
   assert p.name not in ('DirectTransport192.java','DirectConnection192.java','DirectConnectionUi192.java')
  changed=[n for n,h in current.items() if baseline_native.get(n)!=h]
  libraries={n:h for n,h in current.items() if n.startswith('native-libs/')}
  assert len(libraries)==6
  if rebuilt:
   receipt=ROOT/'validation/webfix180-android-build.json';build=json.loads(receipt.read_text())
   assert build['passed'] and build['build']==CODE and build['sourceStableDuringBuild']
   assert build['libraries']==libraries
   for n,h in build['sourceSha256'].items():assert sha(ROOT/n)==h,'Stale native build: '+n
  else:
   assert not changed,'Native changes require --rebuilt-native and fresh build receipt: '+','.join(changed)
   for n in UNCHANGED:assert sha(ROOT/n)==old[n],'ABI/reproduction input changed: '+n
   receipt=ROOT/'validation/android-build174.json';build=json.loads(receipt.read_text())
   assert build['passed'] and build['sourceStableDuringBuild'] and build['libraries']==libraries
  prepared=original['preparedEngineSources']
  if (ROOT/'native-engine').is_dir():
   prepared={p.relative_to(ROOT/'native-engine').as_posix():sha(p) for p in sorted((ROOT/'native-engine').rglob('*')) if p.is_file()}
   if not rebuilt:assert prepared==original['preparedEngineSources'],'Prepared native source changed'
  tracked=dict(current)
  for name in UNCHANGED+tuple('app/src/main/java/org/openbw/androidtest/'+n for n in NETWORK):tracked[name]=sha(ROOT/name)
  tracked['scripts/package_webfix180.py']=sha(Path(__file__))
  if rebuilt:tracked.update(build['sourceSha256'])
  result=dict(passed=True,build=CODE,sourceSha256=tracked,sourceUnchanged=True,
   baselineSourceSha256=baseline_sha,nativeSourcesUnchanged=not any(not n.startswith('native-libs/') for n in changed),
   nativeLibrariesByteIdenticalToBaseline=all(libraries[n]==old[n] for n in libraries),nativeChangedFiles=changed,
   nativeLibraries=libraries,preparedEngineSources=prepared,rebuiltNative=rebuilt,
   nativeBuildReceipt=receipt.relative_to(ROOT).as_posix(),nativeBuildReceiptSha256=sha(receipt),
   scope='Exact baseline source, network implementation and native binary provenance; native rebuild required for native changes.')
  save('webfix180-native.json',result);return result

def inputs():
 paths={p for folder in ('app','native-libs') for p in (ROOT/folder).rglob('*') if p.is_file()}
 paths.update(ROOT/n for n in ('scripts/package_android_offline.py','scripts/package_webfix180.py','vendor/libsmacker/COPYING','vendor/libsmacker/NOTICE.txt'))
 return {p.relative_to(ROOT).as_posix():sha(p) for p in sorted(paths)}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--baseline-source',type=Path,required=True);p.add_argument('--rebuilt-native',action='store_true');p.add_argument('--verify-native-only',action='store_true');a=p.parse_args()
 assert a.rebuilt_native,'Final1.9.2 requires a fresh native build'
 native=verify_native(a.baseline_source,True)
 if a.verify_native_only:print(json.dumps({'passed':True,'rebuiltNative':a.rebuilt_native}));return
 before=inputs()
 subprocess.run([sys.executable,ROOT/'scripts/package_android_offline.py','--tools',ROOT/'.tools','--java-home',ROOT/'.tools/jdk-17.0.21+9'],cwd=ROOT,check=True)
 assert inputs()==before,'Package inputs changed during compilation'
 receipt=ROOT/'build-native/offline-apk/package-report.json';package=json.loads(receipt.read_text())
 assert package['passed'] and (package['versionName'],package['versionCode'])==(VERSION,CODE)
 apk=ROOT/'build-native/offline-apk/aligned-unsigned.apk';assert sha(apk)==package['apkSha256']
 with zipfile.ZipFile(apk) as z:
  assert len(z.namelist())==len(set(z.namelist())) and z.testzip() is None
  assert all(not PurePosixPath(n).is_absolute() and '..' not in PurePosixPath(n).parts for n in z.namelist())
  maps={n for n in z.namelist() if n.lower().endswith(('.scm','.scx'))};assert maps=={'assets/native/weave.scx'}
  payload={n:{'sha256':digest(z.read(n)),'bytes':z.getinfo(n).file_size} for n in z.namelist()}
  for n,h in native['nativeLibraries'].items():assert payload['lib/'+n.removeprefix('native-libs/')]['sha256']==h
 result=dict(passed=True,build=CODE,version=VERSION,sourceSha256=before,packageReportSha256=sha(receipt),unsignedApkSha256=sha(apk),
  baselineSourceSha256=native['baselineSourceSha256'],nativeReceiptSha256=sha(ROOT/'validation/webfix180-native.json'),nativeBuildReceiptSha256=native['nativeBuildReceiptSha256'],
  nativeLibraries=native['nativeLibraries'],nativeSimulationBuild=174,nativeLibrariesByteIdenticalToBaseline=native['nativeLibrariesByteIdenticalToBaseline'],
  nativeSourcesUnchanged=native['nativeSourcesUnchanged'],rebuiltNative=a.rebuilt_native,bundledMaps=sorted(maps),inputsStableDuringPackaging=True,
  androidLint=False,unsignedPayload=payload,scope='Actual Java8, DEX, resources and aligned APK packaging against frozen inputs; native provenance checked separately.')
 save('webfix180-android-package.json',result);print(json.dumps({'passed':True,'packageInputs':len(before),'rebuiltNative':a.rebuilt_native}))
if __name__=='__main__':main()
