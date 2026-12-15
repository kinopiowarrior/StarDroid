#!/usr/bin/env python3
"""Run real archive staging/JNI through map and replay consumers, plus retained map lifecycle checks."""
from pathlib import Path
import argparse, hashlib, json, subprocess, tempfile, time
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--java-home',type=Path,required=True)
 p.add_argument('--native-library',type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/archive-consumers128.json')
 a=p.parse_args();fixture=ROOT/'tests/fixtures/rar128';manifest=json.loads((fixture/'manifest.json').read_text())
 production=[SRC/(name+'.java') for name in ['ArchiveImports','NativeArchive','ZipImportBounds','NativeMaps','MapImportTask','MapImportState','GameDataOperation','NativeReplays','NativeReplayImport']]
 tests=[ROOT/'tests'/name for name in ['ArchiveImportConsumers128Test.java','MapFiles92Test.java','MapImport92Test.java']]
 native=[ROOT/'native/archive'/name for name in ['rar_extract.cpp','rar_jni.cpp']]
 tracked=production+tests+[Path(__file__)]+[path for path in native if path.is_file()]
 before={str(path.relative_to(ROOT)):sha(path) for path in tracked};cases=[];started=time.monotonic()
 def run(command,label):
  completed=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=180)
  print(label,completed.stdout+completed.stderr,flush=True)
  cases.append({'name':label,'passed':completed.returncode==0,'output':completed.stdout+completed.stderr})
  if completed.returncode:raise RuntimeError(label+' failed')
 with tempfile.TemporaryDirectory(prefix='stardroid-archive-consumers128-') as tmp:
  work=Path(tmp);classes=work/'classes'
  run([a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*production,*tests],'compile')
  command=[a.java_home/'bin/java','-Xmx768m','-Djava.library.path='+str(a.native_library.parent.resolve()),'-cp',classes]
  run(command+['org.openbw.androidtest.MapImport92Test'],'retained-map-worker')
  run(command+['org.openbw.androidtest.ArchiveImportConsumers128Test',work/'basic',a.native_library.resolve()],'zip-direct-2048-maps-rollback')
  for case in manifest['archives']:
   volumes=[fixture/name for name in case['volumes']]
   for name,digest in case['sha256'].items():assert sha(fixture/name)==digest
   # Deliberately reverse the selected volume order, as Android pickers may do.
   run(command+['org.openbw.androidtest.ArchiveImportConsumers128Test',work/case['name'],a.native_library.resolve(),'3','2',*reversed(volumes)],case['name'])
  run(command+['org.openbw.androidtest.ArchiveImportConsumers128Test',work/'invalid-content',a.native_library.resolve(),'0','0',fixture/'bad-content.rar'],'invalid-native-admission-payloads')
  split=next(case for case in manifest['archives'] if case['name']=='rar5-volume')
  run(command+['org.openbw.androidtest.ArchiveImportConsumers128Test',work/'missing-volume',a.native_library.resolve(),'0','0',fixture/split['volumes'][0]],'missing-final-volume-cleanup')
 after={str(path.relative_to(ROOT)):sha(path) for path in tracked}
 report={'passed':before==after and all(case['passed'] for case in cases),'sourceSha256':before,'sourcesUnchangedDuringRun':before==after,'nativeLibrarySha256':sha(a.native_library),'fixtureManifestSha256':sha(fixture/'manifest.json'),'cases':cases,'largeMapCount':2048,'physicalAndroidTested':False,'seconds':round(time.monotonic()-started,3),'limits':['Production Java and real UnRAR JNI execute on the host, not an Android document provider.','Synthetic payload validators isolate archive staging/selection/storage; native SCM/SCX and replay-format admission are covered by separate retained engine tests.']}
 a.report.write_text(json.dumps(report,indent=2)+'\n')
 if not report['passed']:raise SystemExit(1)
if __name__=='__main__':main()
