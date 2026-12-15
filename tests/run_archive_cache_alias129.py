#!/usr/bin/env python3
"""Prove the delivered cache-alias regression and the narrow trusted-root fix via actual JNI."""
from pathlib import Path
import argparse,hashlib,json,shutil,struct,subprocess,zipfile,zlib
ROOT=Path(__file__).resolve().parents[1]
BASELINE_SHA='37b6942a61a2396f7a59aa9270763f4d97c60fd30882366d038c602bfc2c3a99'
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--native-library',type=Path,required=True);p.add_argument('--baseline-source',type=Path,required=True);p.add_argument('--output',type=Path,required=True);args=p.parse_args()
    out=args.output.resolve();assert not out.is_relative_to(ROOT);out.mkdir(parents=True,exist_ok=True)
    assert sha(args.baseline_source)==BASELINE_SHA,'Choose the exact delivered1.6.2 sourceZIP'
    java_root='app/src/main/java/org/openbw/androidtest/'
    java_names=[java_root+x+'.java' for x in ['ArchiveImports','NativeArchive','ZipImportBounds']]
    fixtures=ROOT/'tests/fixtures/rar128';manifest=json.loads((fixtures/'manifest.json').read_text())
    tracked=[*java_names,'tests/ArchiveCacheAlias129Test.java','tests/run_archive_cache_alias129.py','patches/native-rar-bounded128.patch','third_party/unrar/BUILD.json',*map(lambda x:str(x.relative_to(ROOT)),(ROOT/'native/archive').glob('*')),*map(lambda x:str(x.relative_to(ROOT)),fixtures.glob('*'))]
    tracked=[n for n in tracked if(ROOT/n).is_file()];before={n:sha(ROOT/n)for n in sorted(tracked)}
    baseline_java=out/'baseline-java';baseline_java.mkdir(exist_ok=True)
    with zipfile.ZipFile(args.baseline_source)as z:
        prefix='StarDroid-1.6.2/'
        for name in java_names:(baseline_java/Path(name).name).write_bytes(z.read(prefix+name))
        previous=json.loads(z.read(prefix+'validation/archive-jni128.json'))
        assert sha(args.native_library)==previous['hostNativeLibrarySha256'],'Use the unchanged verified1.6.2 hostJNI decoder'
        for name in tracked:
            if name.startswith('native/archive/')or name.startswith('patches/')or name.startswith('third_party/')or name==java_root+'NativeArchive.java':
                assert hashlib.sha256(z.read(prefix+name)).hexdigest()==before[name],'Native safety code changed: '+name
        baseline_hashes={name:hashlib.sha256(z.read(prefix+name)).hexdigest()for name in java_names}
    payloads=out/'payloads.tsv';payloads.write_text(''.join(name+'\t'+value['sha256']+'\n'for name,value in manifest['payloads'].items()))
    seed=(fixtures/'stored-seed.rar').read_bytes();corrupt=bytearray(seed);corrupt[corrupt.index(b'RAR128-CRC-PAYLOAD')]^=1;(out/'corrupt.rar').write_bytes(corrupt)
    bad=bytearray(seed);pos=7
    while pos<len(bad):
        flags,size=struct.unpack_from('<HH',bad,pos+3);packed=struct.unpack_from('<I',bad,pos+7)[0]if flags&0x8000 else 0
        if bad[pos+2]==0x74:
            assert bytes(bad[pos+32:pos+40])==b'safe.scx';bad[pos+32:pos+40]=b'../x.scx';struct.pack_into('<H',bad,pos,zlib.crc32(bad[pos+2:pos+size])&65535);break
        pos+=size+packed
    (out/'traversal.rar').write_bytes(bad)
    with zipfile.ZipFile(out/'maps.zip','w',compression=zipfile.ZIP_DEFLATED)as z:z.writestr('Maps/Alpha.scx',bytes([1,10,20,30]))
    results={};logs=[]
    for mode in ['baseline','current']:
        classes=out/(mode+'-classes');work=out/(mode+'-work')
        for path in [classes,work]:
            if path.exists():shutil.rmtree(path)
            path.mkdir()
        inputs=[baseline_java/Path(n).name for n in java_names]if mode=='baseline'else[ROOT/n for n in java_names]
        compile_cmd=[args.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*inputs,ROOT/'tests/ArchiveCacheAlias129Test.java']
        c=subprocess.run(list(map(str,compile_cmd)),capture_output=True,text=True);(out/(mode+'-compile.log')).write_text(c.stdout+c.stderr)
        if c.returncode:raise RuntimeError(c.stdout+c.stderr)
        cmd=[args.java_home/'bin/java','-Xcheck:jni','-Xmx256m','-Djava.library.path='+str(args.native_library.parent),'-cp',classes,'org.openbw.androidtest.ArchiveCacheAlias129Test',mode,fixtures,work,payloads,out/'corrupt.rar',out/'traversal.rar',out/'maps.zip']
        run=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=90);log=run.stdout+run.stderr;(out/(mode+'-run.log')).write_text(log);print(mode+'\n'+log,end='');run.check_returncode();assert'WARNING in native method'not in log
        results[mode]={**json.loads(next(x[7:]for x in run.stdout.splitlines()if x.startswith('RESULT '))),'testCases':[x[5:]for x in run.stdout.splitlines()if x.startswith('PASS ')]}
    assert before=={n:sha(ROOT/n)for n in before},'Sources changed during alias regression'
    assert sha(args.native_library)==previous['hostNativeLibrarySha256'],'Native library changed during regression'
    report={'passed':all(x['passed']for x in results.values()),'cases':sum(x['cases']for x in results.values()),'checks':sum(x['checks']for x in results.values()),'baseline':results['baseline'],'current':results['current'],'sourceSha256':before,'baselineSourceArchiveSha256':BASELINE_SHA,'baselineJavaSha256':baseline_hashes,'hostNativeLibrarySha256':sha(args.native_library),'nativeCodeUnchangedFromDelivered162':True,'inputsUnchangedDuringExecution':True,'physicalAndroidTested':False,'scope':'Exact delivered1.6.2 Java reproduces the screenshot error using a real filesystem ancestor symlink and unchanged productionJNI. CurrentJava resolves only the trusted cache root; RAR4/5/solid/multipart,ZIP,direct files succeed with exact bytes. Cancellation,CRC,traversal,and malicious input/output/member links remain rejected with stage cleanup and external sentinel preservation. JVM -Xcheck:jni enabled.','androidSource':{'url':'https://android.googlesource.com/platform/frameworks/base/+/refs/heads/main/core/jni/com_android_internal_os_Zygote.cpp','blob':'8c7b335e6e868ef233c894ec87ad1ab5715a3e4c','finding':'AOSP app data isolation creates /data/user/0 as a symlink to /data/data. This explains the reproduced trusted ancestor alias; no physical device filesystem was inspected.'}}
    (ROOT/'validation/archive-cache-alias129.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':report['passed'],'cases':report['cases'],'checks':report['checks']}))
if __name__=='__main__':main()
