#!/usr/bin/env python3
"""Package the 1.9.7 Remastered burrow and Dragoon rendering with freshly rebuilt Android ABIs."""
from pathlib import Path, PurePosixPath
import argparse, hashlib, json, subprocess, sys, zipfile
import build_native_normal197 as native_recipe
ROOT=Path(__file__).resolve().parents[1]
VERSION,CODE='1.9.7',188
BASE_SHA='50a84f88939844e465e211d28f674da32e96d6e23487c720e3aeb70ba811d72b'
NETWORK180={'app/src/main/java/org/openbw/androidtest/NativeBridge.java': '31e1e77f9a6902f139c6cb95dd23eab7c6d2bc08445953ccbf6454e504762041', 'app/src/main/java/org/openbw/androidtest/RoomProtocol.java': '6aaaff8984b6a2b680355eec15037664064674438d65453a1bc8afd7fd1c5171', 'app/src/main/java/org/openbw/androidtest/NearbyProtocol.java': '7786f70de135065f13baa298bb6e83ad67b3de572ed8678279ad64ac0df1565c', 'app/src/main/java/org/openbw/androidtest/RoomMatch.java': 'e735514ee0bda1d5272db548b64054f8a040277af3288564d554969687555d43', 'app/src/main/java/org/openbw/androidtest/RoomSnapshot.java': '343bb7fb799fb22882cff994338215d068327b00f896f9acd372a8e1ce3c6de1', 'app/src/main/java/org/openbw/androidtest/NativeNearby.java': '2f41f7661d7b4eb20fe48a077f75fd54e2bb55209430103e82d8aa534d94a156', 'app/src/main/java/org/openbw/androidtest/LocalTransport.java': '30c94db549694a5b8f40aaf3161bffd560ab4253623635f92e88b3be883a584d'}
NATIVE_DIRS=('native/','native-libs/','vendor/','third_party/','patches/')
def digest(b):return hashlib.sha256(b).hexdigest()
def sha(p):return digest(Path(p).read_bytes())
def save(name,d):(ROOT/'validation'/name).write_text(json.dumps(d,indent=2)+'\n')
def native_inputs():
 return {p.relative_to(ROOT).as_posix():sha(p) for folder in NATIVE_DIRS for p in sorted((ROOT/folder).rglob('*')) if p.is_file()}
def verify_native(baseline=None):
 receipt=ROOT/'validation/normal197-android-build.json'
 build=json.loads(receipt.read_text())
 assert build['passed'] and build['build']==CODE and build['sourceStableDuringBuild']
 # Reproduce the same patched source that was frozen for the actual native build.
 subprocess.run([sys.executable,ROOT/'scripts/prepare_native.py'],cwd=ROOT,check=True,capture_output=True)
 current_sources=native_recipe.inputs()
 assert current_sources==build['sourceSha256'],'Native inputs differ from freshly compiled188 inputs'
 libraries={p.relative_to(ROOT).as_posix():sha(p) for p in sorted((ROOT/'native-libs').rglob('*.so'))}
 assert len(libraries)==6 and libraries==build['libraries'],'Native libraries differ from fresh188 build'
 for n,h in NETWORK180.items():assert sha(ROOT/n)==h,'Existing ABI/network contract changed: '+n
 for p in (ROOT/'app/src/main/java').rglob('*.java'):
  assert p.name not in ('DirectTransport192.java','DirectConnection192.java','DirectConnectionUi192.java')
 current=native_inputs();changed=[];identical=False;source_unchanged=False
 if baseline is not None:
  assert sha(baseline)==BASE_SHA,'Wrong published187 source archive'
  with zipfile.ZipFile(baseline) as z:
   assert z.testzip() is None and len(z.namelist())==len(set(z.namelist()))
   assert all(n.startswith('StarDroid-1.9.6/') and '..' not in PurePosixPath(n).parts for n in z.namelist())
   old={n.removeprefix('StarDroid-1.9.6/'):digest(z.read(n)) for n in z.namelist() if not n.endswith('/')}
   prior={n:h for n,h in old.items() if n.startswith(NATIVE_DIRS)}
   assert not(set(prior)-set(current)),'Native source or library removed'
   changed=sorted(n for n,h in current.items() if prior.get(n)!=h)
   identical=all(old.get(n)==h for n,h in libraries.items())
   source_unchanged=not any(not n.startswith('native-libs/') for n in changed)
   for n,h in NETWORK180.items():assert old[n]==h
 prepared={p.relative_to(ROOT/'native-engine').as_posix():sha(p) for p in sorted((ROOT/'native-engine').rglob('*')) if p.is_file()}
 tracked=dict(current_sources);tracked.update(current);tracked.update(NETWORK180)
 tracked['scripts/package_normal197.py']=sha(Path(__file__))
 tracked['validation/normal197-android-build.json']=sha(receipt)
 result=dict(passed=True,build=CODE,sourceSha256=tracked,sourceUnchanged=True,
  baselineSourceSha256=BASE_SHA,baselineArchiveVerified=baseline is not None,
  nativeSourcesUnchanged=source_unchanged,nativeLibrariesByteIdenticalToBaseline=identical,nativeChangedFiles=changed,
  nativeLibraries=libraries,preparedEngineSources=prepared,rebuiltNative=True,reusedNative=False,
  nativeBuildReceipt=receipt.relative_to(ROOT).as_posix(),nativeBuildReceiptSha256=sha(receipt),
  scope='Both Android ABIs rebuilt from frozen source reproduced from shipped archives and patches; all compiled inputs and libraries verified.')
 save('normal197-native.json',result);return result

def inputs():
 paths={p for folder in ('app','native-libs') for p in (ROOT/folder).rglob('*') if p.is_file()}
 paths.update(ROOT/n for n in ('scripts/package_android_offline.py','scripts/package_normal197.py','vendor/libsmacker/COPYING','vendor/libsmacker/NOTICE.txt'))
 return {p.relative_to(ROOT).as_posix():sha(p) for p in sorted(paths)}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--baseline-source',type=Path,required=True);p.add_argument('--verify-native-only',action='store_true');a=p.parse_args()
 native=verify_native(a.baseline_source)
 if a.verify_native_only:print(json.dumps({'passed':True,'rebuiltNative':True}));return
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
  baselineSourceSha256=native['baselineSourceSha256'],nativeReceiptSha256=sha(ROOT/'validation/normal197-native.json'),nativeBuildReceiptSha256=native['nativeBuildReceiptSha256'],
  nativeLibraries=native['nativeLibraries'],nativeSimulationBuild=174,nativeLibrariesByteIdenticalToBaseline=native['nativeLibrariesByteIdenticalToBaseline'],
  nativeSourcesUnchanged=native['nativeSourcesUnchanged'],rebuiltNative=True,reusedNative=False,bundledMaps=sorted(maps),inputsStableDuringPackaging=True,
  androidLint=False,unsignedPayload=payload,scope='Actual Java8, DEX, resources and aligned APK packaging against frozen inputs; native provenance checked separately.')
 save('normal197-android-package.json',result);print(json.dumps({'passed':True,'packageInputs':len(before),'rebuiltNative':True}))
if __name__=='__main__':main()
