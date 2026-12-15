#!/usr/bin/env python3
"""Verify existing patch replacement, cleanup and rollback through real ZIP/RAR import paths."""
import argparse,hashlib,importlib.util,json,os,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
sys.path.insert(0,str(ROOT/'tests'));sys.path.insert(0,str(ROOT/'scripts'))
from create_content_import128 import mpq,archive
from run_game_content_import128 import JAVA_NAMES
from run_lobby_ui94 import method
from build_unrar import build_unrar
sha=lambda p:hashlib.sha256(Path(p).read_bytes()).hexdigest()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--jdk',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--report',type=Path,default=ROOT/'validation/patch-replacement138.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    fixtures=ROOT/'tests/fixtures/content128'
    tracked=[SRC/(name+'.java') for name in JAVA_NAMES]
    tracked += [ROOT/'tests'/name for name in ['PatchReplacement138Harness.java','ContentImportTransaction128Harness.java','run_patch_replacement138.py','run_game_content_import128.py','run_lobby_ui94.py','create_content_import128.py']]
    tracked += [ROOT/'scripts'/name for name in ['build_unrar.py','rebuild_mission_mpq.py']]
    tracked += [ROOT/'third_party/unrar/BUILD.json',ROOT/'vendor/unrarsrc-7.3.2.tar.gz',ROOT/'patches/native-rar-bounded128.patch']
    tracked += [f for f in (ROOT/'native/archive').iterdir() if f.is_file()]
    tracked += [fixtures/name for name in ['patch_rt.mpq','base-rar4.rar','base-rar5.rar','split-rar4.rar','split-rar4.r00','split-rar5.part1.rar','split-rar5.part2.rar']]
    bindings=lambda:{str(f.relative_to(ROOT)):sha(f) for f in tracked}
    # The detector is reviewed/bound as source but is not part of the import-only JVM.
    tracked.append(SRC/'GameDataPatch118.java')
    before=bindings()
    method_names={'MainActivity.java':['importContent','startTitle','showPatchVersion118'],
                  'NativeSurface.java':['title','loadArchives']}
    methods=lambda:{str((SRC/file).relative_to(ROOT))+'#'+name:hashlib.sha256(method((SRC/file).read_text(),name).encode()).hexdigest()
                    for file,names in method_names.items() for name in names}
    method_before=methods()
    # Verify that the normal return path reloads the canonical patch and discards
    # decoded Java artwork. These are source-route checks, not a handset claim.
    title=method((SRC/'NativeSurface.java').read_text(),'title')
    load=method((SRC/'NativeSurface.java').read_text(),'loadArchives')
    assert title.index('loadArchives();')<title.index('art = new NativeArt();')
    assert '"patch_rt.mpq"' in load and 'NativeBridge.open(i,' in load
    assert 'game.title();' in method((SRC/'MainActivity.java').read_text(),'startTitle')
    assert 'GameContentImport.install(' in method((SRC/'MainActivity.java').read_text(),'importContent')
    assert 'GameDataPatch118.inspect(directory)' in method((SRC/'MainActivity.java').read_text(),'showPatchVersion118')
    assert 'return inspectArchive(new File(directory, "patch_rt.mpq"));' in (SRC/'GameDataPatch118.java').read_text()
    steps=[]
    def run(name,cmd):
        r=subprocess.run(list(map(str,cmd)),cwd=ROOT,capture_output=True,text=True,timeout=180)
        (out/(name+'.log')).write_text(r.stdout+r.stderr)
        if r.returncode:raise RuntimeError(name+' failed: '+r.stdout[-4000:]+r.stderr[-4000:])
        assert 'WARNING in native method' not in r.stdout+r.stderr
        result=[json.loads(line[7:]) for line in r.stdout.splitlines() if line.startswith('RESULT ')]
        steps.append({'name':name,'result':result,'logSha256':sha(out/(name+'.log'))})
        print(name,result or 'PASS',flush=True);return result[-1] if result else None
    headers,library=build_unrar('host',output=out/'unrar')
    native=out/'libstardroid_archive.so'
    run('compile-jni',['g++','-std=c++17','-O2','-fPIC','-shared','-fvisibility=hidden','-I'+str(headers),
        '-I'+str(a.jdk/'include'),'-I'+str(a.jdk/'include/linux'),ROOT/'native/archive/rar_extract.cpp',ROOT/'native/archive/rar_jni.cpp',library,
        '-Wl,--version-script='+str(ROOT/'native/archive/exports.map'),'-o',native])
    classes=out/'classes';classes.mkdir(exist_ok=True)
    java=[f for f in tracked if f.suffix=='.java' and f.name!='GameDataPatch118.java']
    run('compile-java',[a.jdk/'bin/javac','--release','8','-encoding','UTF-8','-cp',a.json_jar,'-d',classes,*java])
    generated=out/'fixtures';generated.mkdir(exist_ok=True)
    old=mpq({'test\\patch.bin':b'old-patch-138'});new=mpq({'test\\patch.bin':b'new-patch-138'})
    (generated/'old.mpq').write_bytes(old);(generated/'next.mpq').write_bytes(new)
    patch=archive({'Download/Game/PATCH_RT (2).MPQ':new})
    (generated/'patch.zip').write_bytes(patch)
    (generated/'nested-patch.zip').write_bytes(archive({'Folder/patch.zip':patch}))
    (generated/'nested-rar.zip').write_bytes(archive({'Folder/game.rar':(fixtures/'base-rar5.rar').read_bytes()}))
    (generated/'invalid.zip').write_bytes(archive({'patch_rt.mpq':b'invalid'}))
    (generated/'duplicates.zip').write_bytes(archive({'First/Patch_rt.mpq':new,'Second/PATCH_RT (2).mpq':old}))
    (generated/'nested-duplicates.zip').write_bytes(archive({'Patch_rt.mpq':new,'Folder/patch.zip':patch}))
    # New private directory for each execution; no prior pass can satisfy this run.
    import tempfile
    with tempfile.TemporaryDirectory(prefix='replacement138-',dir=out) as temp:
        temp=Path(temp)
        prefix=[a.jdk/'bin/java','-Xcheck:jni','-ea','-Djava.library.path='+str(out),'-cp',str(classes)+os.pathsep+str(a.json_jar)]
        patch_result=run('patch-replacement',prefix+['org.openbw.androidtest.PatchReplacement138Harness',fixtures,generated,temp/'game',temp/'cache'])
        rollback=run('transaction-rollback',prefix+['org.openbw.androidtest.ContentImportTransaction128Harness',temp/'rollback'])
    assert before==bindings() and method_before==methods(),'Sources changed during validation'
    report={'passed':True,'productionChanged':False,'existingBehaviorConfirmed':True,'sourceSha256':before,
            'extractedMethodSha256':method_before,'patchReplacement':patch_result,'transactionRollback':rollback,
            'routeChecks':6,'hostNativeLibrarySha256':sha(native),'jsonJarSha256':sha(a.json_jar),'steps':steps,
            'scope':'Existing production patch import: direct, filename normalization, nested ZIP/RAR4/RAR5, split RAR, exact replacement bytes, no accumulated backup, cancellation, duplicate rejection, atomic rollback and crash recovery. Current source-route checks confirm archive/artwork reload and patch-version refresh. No production changes needed.',
            'physicalAndroidTested':False}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(a.report)
if __name__=='__main__':main()
