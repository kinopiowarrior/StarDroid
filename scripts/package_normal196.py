#!/usr/bin/env python3
"""Package the 1.9.6 zoom limits with exact published 1.9.5 native reuse."""
from pathlib import Path, PurePosixPath
import argparse, hashlib, json, subprocess, sys, zipfile
import build_native_normal195 as native_recipe
ROOT=Path(__file__).resolve().parents[1]
VERSION,CODE='1.9.6',187
BASE_SHA='af9503229da8c2daf330d0435e928411aa253ffbc75b1b2f394ad00de93b871a'
BUILD184_SHA='5c7d343240d61d48c27fe17a0de11ee3db4c2f12b67ec55b517e24d4c5918ea0'
NETWORK184={'app/src/main/java/org/openbw/androidtest/NativeBridge.java': '31e1e77f9a6902f139c6cb95dd23eab7c6d2bc08445953ccbf6454e504762041', 'app/src/main/java/org/openbw/androidtest/RoomProtocol.java': '6aaaff8984b6a2b680355eec15037664064674438d65453a1bc8afd7fd1c5171', 'app/src/main/java/org/openbw/androidtest/NearbyProtocol.java': '7786f70de135065f13baa298bb6e83ad67b3de572ed8678279ad64ac0df1565c', 'app/src/main/java/org/openbw/androidtest/RoomMatch.java': 'e735514ee0bda1d5272db548b64054f8a040277af3288564d554969687555d43', 'app/src/main/java/org/openbw/androidtest/RoomSnapshot.java': '343bb7fb799fb22882cff994338215d068327b00f896f9acd372a8e1ce3c6de1', 'app/src/main/java/org/openbw/androidtest/NativeNearby.java': '2f41f7661d7b4eb20fe48a077f75fd54e2bb55209430103e82d8aa534d94a156', 'app/src/main/java/org/openbw/androidtest/LocalTransport.java': '30c94db549694a5b8f40aaf3161bffd560ab4253623635f92e88b3be883a584d'}
NATIVE_DIRS=('native/','native-libs/','vendor/','third_party/','patches/')
def digest(b):return hashlib.sha256(b).hexdigest()
def sha(p):return digest(Path(p).read_bytes())
def save(name,d):(ROOT/'validation'/name).write_text(json.dumps(d,indent=2)+'\n')
def native_inputs():
 return {p.relative_to(ROOT).as_posix():sha(p) for folder in NATIVE_DIRS for p in sorted((ROOT/folder).rglob('*')) if p.is_file()}
def verify_native(baseline=None):
 receipt=ROOT/'validation/normal195-android-build.json'
 assert sha(receipt)==BUILD184_SHA,'Published184 native receipt changed'
 build=json.loads(receipt.read_text())
 assert build['passed'] and build['build']==184 and build['sourceStableDuringBuild']
 # Reproduce source only; this does not compile or relabel a historical build.
 subprocess.run([sys.executable,ROOT/'scripts/prepare_native.py'],cwd=ROOT,check=True,capture_output=True)
 current_sources=native_recipe.inputs()
 assert current_sources==build['sourceSha256'],'Native inputs differ from the compiled184 inputs'
 libraries={p.relative_to(ROOT).as_posix():sha(p) for p in sorted((ROOT/'native-libs').rglob('*.so'))}
 assert len(libraries)==6 and libraries==build['libraries'],'Native libraries differ from signed184'
 for n,h in NETWORK184.items():assert sha(ROOT/n)==h,'Existing ABI/network contract changed: '+n
 for p in (ROOT/'app/src/main/java').rglob('*.java'):
  assert p.name not in ('DirectTransport192.java','DirectConnection192.java','DirectConnectionUi192.java')
 current=native_inputs()
 if baseline is not None:
  assert sha(baseline)==BASE_SHA,'Wrong published184 source archive'
  with zipfile.ZipFile(baseline) as z:
   assert z.testzip() is None and len(z.namelist())==len(set(z.namelist()))
   assert all(n.startswith('StarDroid-1.9.5/') and '..' not in PurePosixPath(n).parts for n in z.namelist())
   assert digest(z.read('StarDroid-1.9.5/validation/normal195-android-build.json'))==BUILD184_SHA
   old={n.removeprefix('StarDroid-1.9.5/'):digest(z.read(n)) for n in z.namelist() if not n.endswith('/')}
   assert current=={n:h for n,h in old.items() if n.startswith(NATIVE_DIRS)},'Native source/library inventory changed'
   for n,h in NETWORK184.items():assert old[n]==h
 prepared={p.relative_to(ROOT/'native-engine').as_posix():sha(p) for p in sorted((ROOT/'native-engine').rglob('*')) if p.is_file()}
 tracked=dict(current_sources);tracked.update(current);tracked.update(NETWORK184)
 tracked['scripts/package_normal196.py']=sha(Path(__file__))
 tracked['validation/normal195-android-build.json']=sha(receipt)
 result=dict(passed=True,build=CODE,sourceSha256=tracked,sourceUnchanged=True,
  baselineSourceSha256=BASE_SHA,baselineArchiveVerified=baseline is not None,
  nativeSourcesUnchanged=True,nativeLibrariesByteIdenticalToBaseline=True,nativeChangedFiles=[],
  nativeLibraries=libraries,preparedEngineSources=prepared,rebuiltNative=False,reusedNative=True,
  reusedNativeBuild=184,nativeBuildReceipt=receipt.relative_to(ROOT).as_posix(),nativeBuildReceiptSha256=sha(receipt),
  scope='Exact reuse of published184 native libraries and all compiled inputs, including generated source; no native rebuild performed.')
 save('normal196-native.json',result);return result

def inputs():
 paths={p for folder in ('app','native-libs') for p in (ROOT/folder).rglob('*') if p.is_file()}
 paths.update(ROOT/n for n in ('scripts/package_android_offline.py','scripts/package_normal196.py','vendor/libsmacker/COPYING','vendor/libsmacker/NOTICE.txt'))
 return {p.relative_to(ROOT).as_posix():sha(p) for p in sorted(paths)}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--baseline-source',type=Path,required=True);p.add_argument('--verify-native-only',action='store_true');a=p.parse_args()
 native=verify_native(a.baseline_source)
 if a.verify_native_only:print(json.dumps({'passed':True,'reusedNative':True}));return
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
  baselineSourceSha256=native['baselineSourceSha256'],nativeReceiptSha256=sha(ROOT/'validation/normal196-native.json'),nativeBuildReceiptSha256=native['nativeBuildReceiptSha256'],
  nativeLibraries=native['nativeLibraries'],nativeSimulationBuild=174,nativeLibrariesByteIdenticalToBaseline=native['nativeLibrariesByteIdenticalToBaseline'],
  nativeSourcesUnchanged=native['nativeSourcesUnchanged'],rebuiltNative=False,reusedNative=True,bundledMaps=sorted(maps),inputsStableDuringPackaging=True,
  androidLint=False,unsignedPayload=payload,scope='Actual Java8, DEX, resources and aligned APK packaging against frozen inputs; native provenance checked separately.')
 save('normal196-android-package.json',result);print(json.dumps({'passed':True,'packageInputs':len(before),'reusedNative':True}))
if __name__=='__main__':main()
