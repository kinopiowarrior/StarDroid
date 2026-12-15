#!/usr/bin/env python3
"""Actual RAR/JNI regression and deterministic cache eviction; no phone claim."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, os, shutil, subprocess, sys, zipfile

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
BASE_SHA='4b3f74b0b1963ada8c7ba3b25000f6b2863c63103f133d6d41684091b199b0e8'

def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def execute(command,**kw):return subprocess.run(list(map(str,command)),check=True,**kw)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--work',type=Path,required=True)
    parser.add_argument('--java-home',type=Path,required=True)
    parser.add_argument('--baseline-source',type=Path,required=True)
    args=parser.parse_args();work=args.work.resolve();work.mkdir(parents=True,exist_ok=True)
    assert sha(args.baseline_source)==BASE_SHA
    tracked=[ROOT/x for x in ('native/archive/rar_extract.cpp','native/archive/rar_extract.h','native/archive/rar_jni.cpp',
        'native/archive/unicode_fold.h','native/archive/exports.map','tests/native_rar_storage170.cpp',
        'tests/ImportStorage170Test.java','tests/run_import_storage170.py','tests/run_native_rar128.py',
        'tests/native_rar128.cpp','scripts/build_unrar.py','third_party/unrar/BUILD.json','patches/native-rar-bounded128.patch')]
    tracked += [SRC/x for x in ('MainActivity.java','ArchiveImports.java','ImportStaging170.java','NativeArchive.java','ZipImportBounds.java')]
    hashes=lambda:{str(x.relative_to(ROOT)):sha(x) for x in tracked}
    before=hashes()
    activity=(SRC/'MainActivity.java').read_text()
    assert activity.count('archiveWork170()')==6, 'Every app archive route must use private work storage'
    assert 'ImportStaging170.directory(getNoBackupFilesDir())' in activity
    assert 'io.execute(() -> ImportStaging170.cleanLegacyCache(legacyArchiveCache170));' in activity
    spec=importlib.util.spec_from_file_location('unrar170',ROOT/'scripts/build_unrar.py')
    mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
    headers,library=mod.build_unrar('host',output=work/'unrar')
    old=work/'baseline';old.mkdir(exist_ok=True)
    with zipfile.ZipFile(args.baseline_source) as archive:
        for name in ('rar_extract.cpp','rar_extract.h'):
            (old/name).write_bytes(archive.read('StarDroid-1.8.27/native/archive/'+name))
    exe=work/'rar170';baseline=work/'rar169'
    for target,implementation,extra in ((exe,ROOT/'native/archive/rar_extract.cpp',['-DRAR_STORAGE_FINAL170']),
                                        (baseline,old/'rar_extract.cpp',[])):
        execute(['g++','-std=c++17','-O2','-I'+str(headers),'-I'+str(ROOT/'native/archive'),
            '-DRAR_STORAGE_IMPLEMENTATION="'+str(implementation)+'"',*extra,
            ROOT/'tests/native_rar_storage170.cpp',library,'-o',target])
    fixture=ROOT/'tests/fixtures/rar128/hierarchy-seed.rar'
    results=[]
    def native(label,mode,expect,error=None,program=exe,env=None):
        folder=work/('case-'+str(len(results)))
        if folder.exists():shutil.rmtree(folder)
        folder.mkdir()
        output=folder/'output';output.mkdir(exist_ok=True)
        outside=folder/'outside';outside.mkdir(exist_ok=True);(outside/'keep').write_text('keep')
        r=subprocess.run([str(program),str(output),str(fixture),mode],capture_output=True,text=True,env=env)
        line=next(x for x in r.stdout.splitlines() if x.startswith('RESULT\t'))
        fields=line.split('\t');assert (r.returncode==0)==expect,(label,r.stdout,r.stderr)
        assert (fields[1]=='1')==expect,(label,line)
        if error:assert error in fields[-1],(label,line)
        if not expect:assert not output.exists() or not list(output.iterdir()),(label,'partial files')
        assert (outside/'keep').read_text()=='keep'
        results.append({'case':label,'expectedSuccess':expect,'error':fields[-1]})
    native('baseline deleted-cache directory reproduces reported message','evict',False,
           'Cannot create a RAR output folder.',baseline)
    native('deleted work directory reports ENOENT and free storage','evict',False,'ENOENT=2')
    assert 'MiB available' in results[-1]['error']
    native('replacement directory cannot redirect open output FD','replace',False,'ENOENT=2')
    native('fresh nested output','normal',True)
    native('existing directory race remains accepted','existing',True)
    native('symlink inserted during extraction remains rejected','symlink',False,'Unsafe or unreadable')
    native('bounded ASCII diagnostic for astral paths','diagnostic',True)
    for error,number in [('ENOSPC',28),('EDQUOT',122),('EACCES',13),('EROFS',30),('EIO',5)]:
        fault=work/('fault-'+error+'.c');shared=work/('fault-'+error+'.so')
        fault.write_text('#include <errno.h>\n#include <sys/types.h>\nint mkdirat(int d,const char*p,mode_t m){errno='+str(number)+';return -1;}\n')
        execute(['cc','-shared','-fPIC',fault,'-o',shared])
        native(error+' preserves failing folder and storage context','normal',False,error,
               env={**os.environ,'LD_PRELOAD':str(shared)})
        assert 'MiB available' in results[-1]['error'] and '(Fold)' in results[-1]['error']

    # Real native library through actual Java ArchiveImports callbacks.
    jni=work/'libstardroid_archive.so'
    execute(['g++','-std=c++17','-O2','-fPIC','-shared','-fvisibility=hidden','-I'+str(headers),
        '-I'+str(args.java_home/'include'),'-I'+str(args.java_home/'include/linux'),
        ROOT/'native/archive/rar_extract.cpp',ROOT/'native/archive/rar_jni.cpp',library,
        '-Wl,--version-script='+str(ROOT/'native/archive/exports.map'),'-o',jni])
    classes=work/'classes';classes.mkdir(exist_ok=True)
    execute([args.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,
        *[SRC/n for n in ('ArchiveImports.java','ImportStaging170.java','NativeArchive.java','ZipImportBounds.java')],
        ROOT/'tests/ImportStorage170Test.java'])
    if (work/'java-work').exists():shutil.rmtree(work/'java-work')
    jrun=execute([args.java_home/'bin/java','-Xcheck:jni','-Djava.library.path='+str(work),'-cp',classes,
        'org.openbw.androidtest.ImportStorage170Test',work/'java-work',fixture],capture_output=True,text=True)
    (work/'jni-test.log').write_text(jrun.stdout+jrun.stderr)
    java=json.loads(next(x[7:] for x in jrun.stdout.splitlines() if x.startswith('RESULT ')))

    # Reuse every historical native regression without overwriting its receipt.
    original=ROOT/'tests/run_native_rar128.py'
    code=original.read_text();old_report="ROOT/'validation/native-rar128.json'"
    assert code.count(old_report)==1
    code=code.replace(old_report,"ROOT/'validation/native-rar-regression170.json'")
    saved_argv=sys.argv
    try:
        sys.argv=[str(original),'--work',str(work/'native-regression')]
        exec(compile(code,str(original),'exec'),{'__name__':'__main__','__file__':str(original)})
    finally:sys.argv=saved_argv
    native_report=json.loads((ROOT/'validation/native-rar-regression170.json').read_text())
    execute([sys.executable,ROOT/'tests/run_archive_imports128.py','--java-home',args.java_home,
        '--output',work/'archive-regression','--report',ROOT/'validation/archive-imports170.json'])
    archive_report=json.loads((ROOT/'validation/archive-imports170.json').read_text())
    assert before==hashes(),'Sources changed during tests'
    report={'passed':True,'testedBuild':170,'sourceSha256':before,'baselineSourceSha256':BASE_SHA,
        'baselineExtractorSha256':sha(old/'rar_extract.cpp'),'fixtureSha256':sha(fixture),
        'nativeCases':results,'javaJni':java,
        'nativeRegression':native_report,'archiveRegression':archive_report,
        'testBinaries':{p.name:sha(p) for p in (exe,baseline,jni)},'physicalAndroidTested':False,
        'exactUserArchiveAvailable':False,
        'scope':'Exact baseline reproduces reported folder error when its open cache output directory is deleted. Final private staging survives deletion of the separate Android-style cache through actual JNI extraction. Zero/missing/low storage, stale/active stages, cancellation/corruption, paths and full existing synthetic RAR/ZIP regressions tested. Cache eviction is a reproduced failure mode, not a proven diagnosis of the unprovided phone/archive.'}
    (ROOT/'validation/import-storage170.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'nativeCases':len(results),'javaChecks':java['checks'],
        'nativeRegressionCases':native_report['tests'],'archiveRegressionChecks':archive_report.get('checks')}))

if __name__=='__main__':main()
