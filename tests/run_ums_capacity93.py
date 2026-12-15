#!/usr/bin/env python3
"""Run the nonblocking authored-unit capacity notice and metadata regression."""
from pathlib import Path
import argparse, hashlib, json, os, subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--java-home',type=Path,required=True)
p.add_argument('--chk',type=Path,help='Extracted caller-owned Lurker Defense SOLO1.37 scenario.chk')
a=p.parse_args();out=root/'build-native/ums-capacity93';out.mkdir(parents=True,exist_ok=True)
src=root/'app/src/main/java/org/openbw/androidtest';jar=root/'build-native/json-20240303.jar'
stub=out/'android/content/res/AssetManager.java';stub.parent.mkdir(parents=True,exist_ok=True)
stub.write_text('package android.content.res; import java.io.*; public final class AssetManager { private final File root; public AssetManager(File root){this.root=root;} public InputStream open(String path)throws IOException{return new FileInputStream(new File(root,path));}}\n')
files=[src/(n+'.java') for n in ['NativeMapInfo','NativeMapCheck','NativeMaps','BundledUmsMaps']]+[root/'tests/UmsMapInfo89Test.java',root/'tests/UmsCapacity93Test.java',stub]
def digest(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def hashes():return {str(f.relative_to(root)):digest(f) for f in [*files,Path(__file__).resolve()]}
before=hashes();original=digest(a.chk) if a.chk else None
java=a.java_home/'bin/java';javac=a.java_home/'bin/javac'
subprocess.run([str(javac),'-encoding','UTF-8','--release','8','-cp',str(jar),'-d',str(out/'classes'),*map(str,files)],check=True)
results=[]
for name,args in [('UmsCapacity93Test',[str(a.chk.resolve())] if a.chk else []),('UmsMapInfo89Test',[])]:
 r=subprocess.run([str(java),'-Dfile.encoding=UTF-8','-Xmx128m','-cp',str(out/'classes')+os.pathsep+str(jar),'org.openbw.androidtest.'+name,*args],capture_output=True,text=True)
 print(r.stdout+r.stderr,end='');results.append({'name':name,'exitCode':r.returncode,'output':r.stdout+r.stderr})
unchanged=before==hashes();input_unchanged=not a.chk or original==digest(a.chk)
report={'passed':all(x['exitCode']==0 for x in results) and unchanged and input_unchanged,'sourceUnchangedDuringRun':unchanged,'callerInputUnchangedDuringRun':input_unchanged,'scope':'Production Java metadata advisory:3400 boundary, appended UNIT sections, P9 placements, invalid/off-map padding, combined warnings, uploaded Lurker below extended capacity, unchanged map CHK. Count is authored records with centers in bounds; not an exact live-unit census or physical-device UI verification.','sourceSha256':before,'results':results,'uploadedChkSha256':original}
(root/'validation/ums-capacity93.json').write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit(1)
