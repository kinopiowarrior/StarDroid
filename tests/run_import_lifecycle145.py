#!/usr/bin/env python3
"""Audit actual MainActivity import lifecycle with recorded Android/provider adapters."""
from pathlib import Path
import argparse,hashlib,json,os,subprocess
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/import-lifecycle145');a=p.parse_args()
 a.output.mkdir(parents=True,exist_ok=True);pkg=a.output/'org/openbw/androidtest';pkg.mkdir(parents=True,exist_ok=True)
 names=['importGameData145','beginGameDataImport145','installationProgress145']
 source=(SRC/'MainActivity.java').read_text();template=ROOT/'tests/ImportLifecycle145Harness.java.in'
 java=template.read_text().replace('/* PRODUCTION_METHODS */','\n'.join(method(source,name)for name in names));target=pkg/'ImportLifecycle145Harness.java';target.write_text(java)
 files=[SRC/'MainActivity.java',SRC/'GameDataOperation.java',SRC/'ArchiveImports.java',SRC/'NativeArchive.java',SRC/'ZipImportBounds.java',template,Path(__file__),ROOT/'tests/run_lobby_ui94.py']
 before={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest()for f in files}
 classes=a.output/'classes';classes.mkdir(exist_ok=True)
 subprocess.run([str(a.java_home/'bin/javac'),'-encoding','UTF-8','-d',str(classes),str(target),str(SRC/'GameDataOperation.java'),str(SRC/'ArchiveImports.java'),str(SRC/'NativeArchive.java'),str(SRC/'ZipImportBounds.java')],check=True)
 r=subprocess.run([str(a.java_home/'bin/java'),'-ea','-cp',str(classes),'org.openbw.androidtest.ImportLifecycle145Harness'],check=True,capture_output=True,text=True)
 assert before=={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest()for f in files},'Production changed during audit'
 report={'passed':True,'testedBuild':145,'physicalAndroid':False,'result':json.loads(r.stdout.split('RESULT ')[1]),'scope':'Unchanged extracted production MainActivity import methods, real process-wide mutation lease and archive grouping/check methods. Recording Android/provider/decoder adapters verify worker-thread metadata, delayed main-menu guard, URI snapshot, one lease/grant owner, complete multipart+metadata routing, errors/cancellation/OOM and destroyed-activity cleanup. No physical device/provider claim.','sourceSha256':before}
 (ROOT/'validation/import-lifecycle145.json').write_text(json.dumps(report,indent=2)+'\n');print(r.stdout,end='')
if __name__=='__main__':main()
