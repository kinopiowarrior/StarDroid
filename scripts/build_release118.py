#!/usr/bin/env python3
"""Build and sign test118 after its explicit current validation gates pass.

No downloads or signing inputs are embedded. The separate unsigned/sign phases
bind the exact sources, libraries, and gates before a private release key is used.
"""
from pathlib import Path
import argparse, datetime, fcntl, hashlib, importlib.util, json, os, re, subprocess, sys, time, zipfile

ROOT=Path(__file__).resolve().parents[1]
BASE=ROOT.parent
spec=importlib.util.spec_from_file_location('package118',ROOT/'scripts/package_test118.py')
seal=importlib.util.module_from_spec(spec);spec.loader.exec_module(seal)
need=seal.require
BUILD=ROOT/'build-native/android118'
PINNED={
 'platform-35_r02.zip':('sha1','0bb560a90a7a2cbd0dd8348224d518b638fe7949'),
 'build-tools_r35_linux.zip':('sha1','2cfaa0bbb2336e9ec18ed3ecea84fa2e2af607bc'),
 'android-ndk-r27d-linux.zip':('sha1','22105e410cf29afcf163760cc95522b9fb981121'),
 'OpenJDK17U-jdk_x64_linux_hotspot_17.0.21_9.tar.gz':('sha256','8b9b611d917e3dfd8419d3566b5949226f69b052fed7e109c1368add1dfe8711'),
}

def inventory():
 paths=[]
 for directory in ('app','native','native-engine','vendor'):
  paths += [p for p in (ROOT/directory).rglob('*') if p.is_file() and not any(part in {'build','__pycache__','.gradle'} for part in p.relative_to(ROOT).parts)]
 paths += [ROOT/p for p in ('scripts/build_native_engine.py','scripts/package_android_offline.py','scripts/build_release118.py')]
 return {p.relative_to(ROOT).as_posix():seal.file_sha(p) for p in sorted(set(paths))}

def gates():
 plan_path=ROOT/'tests/release_plan118.json';plan=json.loads(plan_path.read_text())
 seal.validate_scope(plan);seal.validate_compatibility_versions()
 names=plan['reports'];need(names and len(names)==len(set(names)),'Unique current report inventory required')
 for name in names:seal.validate_report(name)
 seal.validate_reproduction('validation/source-reproduction118.json')
 seal.validate_original_map()
 names=names+['tests/release_plan118.json','validation/source-reproduction118.json']
 return {name:seal.file_sha(ROOT/name) for name in names}

def libraries():
 return {f'lib/{abi}/{name}':seal.file_sha(ROOT/'native-libs'/abi/name)
  for abi in ('arm64-v8a','x86_64') for name in ('libopenbw.so','libsmacker.so')}

def run(name,command,env=None,display=None):
 log=BUILD/(name+'.log');start=time.monotonic()
 with log.open('w') as output:
  result=subprocess.run(list(map(str,command)),cwd=ROOT,env=env,stdout=output,stderr=subprocess.STDOUT)
 row=dict(name=name,command=list(map(str,display or command)),exitCode=result.returncode,
  seconds=round(time.monotonic()-start,3),logSha256=seal.file_sha(log))
 need(result.returncode==0,'Build step failed: '+name+'; see '+str(log))
 return row,log.read_text()

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('phase',choices=['unsigned','sign'])
 p.add_argument('--tools',type=Path,required=True)
 p.add_argument('--java-home',type=Path,required=True)
 p.add_argument('--native-receipt',type=Path,help='Reuse native-only builds only when exact sources, tools and libraries still match')
 p.add_argument('--signing-details',type=Path)
 p.add_argument('--key-store',type=Path)
 args=p.parse_args();BUILD.mkdir(parents=True,exist_ok=True);(ROOT/'dist').mkdir(exist_ok=True)
 tools=args.tools.resolve();java=args.java_home.resolve()/'bin/java';bt=tools/'android-15'
 baseline=BASE/'inputs/StarDroid-1.1.1-UMS-test117.apk'
 need(seal.file_sha(baseline)==seal.BASELINE_APK_SHA256,'Baseline APK differs')
 tool_receipts={}
 for name,(algorithm,digest) in PINNED.items():
  data=(tools/name).read_bytes();need(hashlib.new(algorithm,data).hexdigest()==digest,'Pinned tool differs: '+name)
  tool_receipts[name]=dict(pinAlgorithm=algorithm,pinDigest=digest,sha256=hashlib.sha256(data).hexdigest())
 before=inventory();gate_hashes=gates();compatibility=seal.validate_compatibility_versions()
 unsigned=BUILD/'aligned-unsigned.apk';stage_path=BUILD/'unsigned-stage.json'
 if args.phase=='unsigned':
  env=os.environ.copy();env['STARDROID_ANDROID_TOOLS']=str(tools)
  steps=[]
  if args.native_receipt:
   native=json.loads(args.native_receipt.read_text())
   need(native.get('build')==118 and native.get('passed') is True and native.get('sourceUnchangedDuringBuild') is True,'Native-only receipt failed')
   need(native.get('sourceSha256')==before and native.get('toolArchiveReceipts')==tool_receipts,'Native-only receipt is stale')
   need(native.get('nativeLibrarySha256')==libraries(),'Native-only library bytes changed')
   steps=native.get('nativeBuildSteps',[])
   need(len(steps)==2 and [s.get('name') for s in steps]==['native-arm64-v8a','native-x86_64'] and all(s.get('exitCode')==0 for s in steps),'Native-only receipt needs both successful ABIs')
   for step in steps:need(seal.file_sha(BUILD/(step['name']+'.log'))==step.get('logSha256'),'Native-only build log changed')
  else:
   for abi in ('arm64-v8a','x86_64'):
    lock=BASE/'private/native-compile-a118.lock';lock.parent.mkdir(exist_ok=True)
    with lock.open('a') as f:
     fcntl.flock(f,fcntl.LOCK_EX)
     row,_=run('native-'+abi,[sys.executable,ROOT/'scripts/build_native_engine.py',abi,'--skip-prepare'],env)
    steps.append(row)
  row,_=run('android-package',[sys.executable,ROOT/'scripts/package_android_offline.py','--tools',tools,'--java-home',args.java_home.resolve(),'--output',unsigned]);steps.append(row)
  need(before==inventory() and gate_hashes==gates(),'Sources or gates changed during unsigned build')
  report=dict(build=118,passed=True,sourceSha256=before,validationGates=gate_hashes,
   compatibilityVersions=compatibility,nativeLibrarySha256=libraries(),nativeBuildSteps=steps[:2],buildSteps=steps,
   unsignedSha256=seal.file_sha(unsigned),toolArchiveReceipts=tool_receipts,sourceUnchangedDuringBuild=True)
  stage_path.write_bytes(seal.json_bytes(report));print(json.dumps(dict(unsignedBuilt=True,sha256=report['unsignedSha256'])));return
 need(args.signing_details is not None and args.key_store is not None,'Private signing inputs required')
 stage=json.loads(stage_path.read_text());stage_hash=seal.file_sha(stage_path)
 need(stage.get('passed') is True and stage.get('build')==118,'Unsigned stage is not successful118')
 need(stage['sourceSha256']==before and stage['validationGates']==gate_hashes and stage['compatibilityVersions']==compatibility,'Unsigned stage is stale')
 need(stage['unsignedSha256']==seal.file_sha(unsigned) and stage['nativeLibrarySha256']==libraries(),'Unsigned output or libraries changed')
 need(stage['toolArchiveReceipts']==tool_receipts,'Build/sign tool archives differ')
 private={}
 for line in args.signing_details.read_text().splitlines():
  if ':' in line:
   key,value=line.split(':',1);private[key.strip()]=value.strip()
 env=os.environ.copy();env['STAR118_STORE_PASS']=private['Keystore password'];env['STAR118_KEY_PASS']=private['Key password']
 apk=ROOT/'dist'/(seal.LABEL+'.apk')
 command=[java,'-jar',bt/'lib/apksigner.jar','sign','--ks',args.key_store.resolve(),'--ks-type','PKCS12','--ks-key-alias',private['Alias'],'--ks-pass','env:STAR118_STORE_PASS','--key-pass','env:STAR118_KEY_PASS','--out',apk,unsigned]
 display=list(command);display[display.index('--ks-key-alias')+1]='<private release key alias>'
 row,_=run('sign',command,env,display);steps=stage['buildSteps']+[row]
 row,verify=run('verify-signature',[java,'-jar',bt/'lib/apksigner.jar','verify','--verbose','--print-certs',apk]);steps.append(row)
 row,original=run('verify-baseline',[java,'-jar',bt/'lib/apksigner.jar','verify','--print-certs',baseline]);steps.append(row)
 pattern=r'certificate SHA-256 digest: ([0-9a-f]+)'
 certs=re.findall(pattern,verify);baseline_certs=re.findall(pattern,original)
 need(len(certs)==1 and certs==baseline_certs and certs[0]=='40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e','Signer differs from delivered117')
 row,_=run('verify-alignment',[bt/'zipalign','-c','-P','16','4',apk]);steps.append(row)
 row,badging=run('verify-manifest',[bt/'aapt','dump','badging',apk]);steps.append(row)
 for expected in ("name='org.openbw.androidtest'","versionCode='118'","versionName='1.1.1'","sdkVersion:'26'","targetSdkVersion:'35'"):need(expected in badging,'Manifest mismatch: '+expected)
 libs=libraries()
 with zipfile.ZipFile(apk) as archive:
  need(archive.testzip() is None,'APK ZIP integrity failed')
  need(not any(n.endswith(('.js','.html','.wasm')) for n in archive.namelist()),'Unexpected web runtime in native APK')
  for name,digest in libs.items():need(seal.sha(archive.read(name))==digest,'Signed APK native library differs: '+name)
 need(before==inventory() and gate_hashes==gates() and stage_hash==seal.file_sha(stage_path),'Sources, gates, or unsigned stage changed during signing')
 report=dict(build=118,compatibilityVersions=compatibility,passed=True,signed=True,matchingTest117Signer=True,
  baselineApkSha256=seal.BASELINE_APK_SHA256,sourceUnchangedDuringBuild=True,unsignedStageSourceBound=True,
  unsignedStageSha256=stage_hash,physicalAndroidTest=False,androidLint=False,gradle=False,freshAapt2JavacD8=True,
  apkSha256=seal.file_sha(apk),apkBytes=apk.stat().st_size,certificateSha256=certs[0],manifestVerified=True,
  minimumSdk=26,targetSdk=35,zipAlignment16KiBVerified=True,nativeLibrarySha256=libs,toolArchiveReceipts=tool_receipts,
  sourceSha256=before,nativeBuildSteps=stage['nativeBuildSteps'],buildSteps=steps,validationGatesAtSigning=gate_hashes,
  createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat())
 (ROOT/'validation/android-build118.json').write_bytes(seal.json_bytes(report))
 print(json.dumps(dict(signed=True,passed=True,apkSha256=report['apkSha256'],matchingTest117Signer=True)))

if __name__=='__main__':main()
