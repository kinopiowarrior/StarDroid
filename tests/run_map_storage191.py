#!/usr/bin/env python3
"""Reproduce fresh-install map storage regression against exact public1.9 worker."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, subprocess, time, zipfile
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
BASE_SHA='dee7ef6e8fcc33f78f55000eabd077877a31e4df4aa47d4c3ee25b9bfa970c50'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-source',type=Path,required=True)
    p.add_argument('--jdk',type=Path,default=ROOT/'.tools/jdk-17.0.21+9')
    p.add_argument('--output',type=Path,required=True)
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    assert not any(out.iterdir()),'Use a fresh output directory'
    assert sha(a.baseline_source)==BASE_SHA,'Expected exact released public1.9 source'
    names='ArchiveImports NativeArchive ZipImportBounds NativeMaps MapImportTask MapImportState GameDataOperation ImportStaging170'.split()
    tests=['MapImportStorage191Test.java','MapFiles92Test.java','MapImport92Test.java','ImportStorage170Test.java']
    tracked=[SRC/(name+'.java') for name in names]+[ROOT/'tests'/name for name in tests]+[Path(__file__).resolve(),ROOT/'scripts/build_unrar.py',ROOT/'third_party/unrar/BUILD.json',ROOT/'native/archive/rar_extract.cpp',ROOT/'native/archive/rar_extract.h',ROOT/'native/archive/rar_jni.cpp',ROOT/'native/archive/unicode_fold.h',ROOT/'native/archive/exports.map']
    fixtures=ROOT/'tests/fixtures/rar128'
    tracked += [fixtures/name for name in ['rar4.rar','rar5.rar','rar5-solid.rar','hierarchy-seed.rar','manifest.json']]
    before={str(f.relative_to(ROOT)):sha(f) for f in tracked};steps=[]
    def run(label,command):
        started=time.monotonic();r=subprocess.run(list(map(str,command)),cwd=ROOT,capture_output=True,text=True,timeout=300)
        log=out/(label+'.log');log.write_text(r.stdout+r.stderr)
        step={'name':label,'exitCode':r.returncode,'seconds':round(time.monotonic()-started,3),'log':str(log),'logSha256':sha(log)}
        results=[json.loads(s[7:]) for s in r.stdout.splitlines() if s.startswith('RESULT ')]
        if results:step['results']=results
        steps.append(step);print(label,r.returncode,flush=True)
        if r.returncode:raise RuntimeError((r.stdout+r.stderr)[-6000:])
        return results[-1] if results else None
    spec=importlib.util.spec_from_file_location('unrar191',ROOT/'scripts/build_unrar.py');module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    headers,library=module.build_unrar('host',output=out/'unrar')
    shared=out/'libstardroid_archive.so'
    run('compile-jni',['g++','-std=c++17','-O2','-fPIC','-shared','-fvisibility=hidden','-I'+str(headers),'-I'+str(a.jdk/'include'),'-I'+str(a.jdk/'include/linux'),ROOT/'native/archive/rar_extract.cpp',ROOT/'native/archive/rar_jni.cpp',library,'-Wl,--version-script='+str(ROOT/'native/archive/exports.map'),'-o',shared])
    with zipfile.ZipFile(a.baseline_source) as z:baseline=z.read('StarDroid-1.9/app/src/main/java/org/openbw/androidtest/MapImportTask.java')
    old=out/'baseline-src/MapImportTask.java';old.parent.mkdir();old.write_bytes(baseline)
    results={}
    for label in ['baseline','candidate']:
        classes=out/label/'classes';classes.mkdir(parents=True)
        source=[old if name=='MapImportTask' and label=='baseline' else SRC/(name+'.java') for name in names]
        run(label+'-compile',[a.jdk/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*source,*[ROOT/'tests'/name for name in tests]])
        java=[a.jdk/'bin/java','-Xcheck:jni','-ea','-Djava.library.path='+str(out),'-cp',classes]
        results[label]=run(label+'-fresh-import',[*java,'org.openbw.androidtest.MapImportStorage191Test',out/label/'work',fixtures,label])
        if label=='candidate':
            run('retained-worker92',[*java,'org.openbw.androidtest.MapImport92Test'])
            results['retainedStaging170']=run('retained-staging170',[*java,'org.openbw.androidtest.ImportStorage170Test',out/'retained-staging',fixtures/'hierarchy-seed.rar'])
    archiveReport=ROOT/'validation/archive-imports191.json'
    run('retained-archives128',['python3',ROOT/'tests/run_archive_imports128.py','--java-home',a.jdk,'--output',out/'archive-regression','--report',archiveReport])
    archive=json.loads(archiveReport.read_text());assert archive['passed']
    assert before=={str(f.relative_to(ROOT)):sha(f) for f in tracked},'Sources changed during execution'
    report={'passed':True,'version':'1.9.1','sourceSha256':before,'baselineSourceSha256':BASE_SHA,'baselineWorkerSha256':sha(old),'results':results,'steps':steps,'archiveRegression':archive,'nativeLibrarySha256':sha(shared),'sourceUnchangedDuringRun':True,'physicalAndroidTested':False,'reporterMapAvailable':False,'scope':'Exact1.9 worker reproduces reported insufficient-space message on a nonexistent no_backup/archive-work path despite host free space, and succeeds once that folder exists. Candidate uses existing bounded ArchiveImports staging and space checks. Actual Java map worker/SCM/SCX/ZIP/RAR4/RAR5/JNI, fresh and recreated staging, empty separate destination, blocked paths, provider and CRC failures, cleanup/preservation, low/zero/unknown storage and overflow guards tested. Synthetic map bytes isolate storage admission; this is not an Android SAF/provider or reported map playthrough. Retained map/state and archive safety suites also rerun.'}
    (ROOT/'validation/import-storage191.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'results':results,'archiveChecks':archive.get('checks')}))
if __name__=='__main__':main()
