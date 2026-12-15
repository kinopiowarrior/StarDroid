#!/usr/bin/env python3
"""Run production ArchiveImports through actual host JNI and the shipped UnRAR reader."""
from pathlib import Path
import argparse
import hashlib
import json
import shutil
import subprocess
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--java-home',type=Path,required=True)
    p.add_argument('--native-library',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--report',type=Path,help='Write a current release report without replacing the historical128 report')
    args=p.parse_args();out=args.output.resolve();assert not out.is_relative_to(ROOT)
    out.mkdir(parents=True,exist_ok=True)
    for name in ['classes','work']:
        if (out/name).exists():shutil.rmtree(out/name)
        (out/name).mkdir()
    fixtures=ROOT/'tests/fixtures/rar128';manifest=json.loads((fixtures/'manifest.json').read_text())
    for entry in manifest['archives']:
        for name,digest in entry['sha256'].items():assert hashlib.sha256((fixtures/name).read_bytes()).hexdigest()==digest,name
    corrupt=bytearray((fixtures/'stored-seed.rar').read_bytes());corrupt[corrupt.index(b'RAR128-CRC-PAYLOAD')]^=1;(out/'corrupt.rar').write_bytes(corrupt)
    payloads=out/'payloads.tsv';payloads.write_text(''.join(name+'\t'+value['sha256']+'\n' for name,value in manifest['payloads'].items()))
    archives=out/'archives.tsv';archives.write_text(''.join('\t'.join([entry['name'],*entry['volumes']])+'\n' for entry in manifest['archives']))
    production=[SRC/(n+'.java') for n in ['ArchiveImports','ZipImportBounds','NativeArchive']]
    tracked=production+[ROOT/'tests/ArchiveJni128Test.java',Path(__file__),*sorted((ROOT/'native/archive').glob('*')),*sorted(fixtures.glob('*'))]
    hashes=lambda:{str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in tracked if f.is_file()}
    before=hashes();lib_hash=hashlib.sha256(args.native_library.read_bytes()).hexdigest()
    c=subprocess.run([str(args.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-d',str(out/'classes'),*map(str,production),str(ROOT/'tests/ArchiveJni128Test.java')],capture_output=True,text=True)
    (out/'compile.log').write_text(c.stdout+c.stderr)
    if c.returncode:raise RuntimeError(c.stdout+c.stderr)
    r=subprocess.run([str(args.java_home/'bin/java'),'-Xcheck:jni','-Xmx256m','-Djava.library.path='+str(args.native_library.parent),'-cp',str(out/'classes'),'org.openbw.androidtest.ArchiveJni128Test',str(fixtures),str(out/'work'),str(payloads),str(archives)],capture_output=True,text=True,timeout=120)
    (out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr,end='');r.check_returncode()
    assert 'WARNING in native method' not in r.stdout+r.stderr, 'JNI runtime reported misuse'
    assert before==hashes() and lib_hash==hashlib.sha256(args.native_library.read_bytes()).hexdigest(),'Input changed during verification'
    result=json.loads(next(line[7:] for line in r.stdout.splitlines() if line.startswith('RESULT ')))
    report={**result,'sourceSha256':before,'hostNativeLibrarySha256':lib_hash,'inputsUnchangedDuringExecution':True,'testCases':[line[5:] for line in r.stdout.splitlines() if line.startswith('PASS ')],'scope':'Production Java staging and NativeArchive JNI with the actual native UnRAR reader, synthetic RAR4/RAR5/solid/split/Unicode payloads verified by SHA256. Java callback exceptions/cancellation and native failures must clean private staging. JVM -Xcheck:jni enabled.','physicalAndroidTested':False,'nativeRarDecoderTestedByThisSuite':True}
    report_path=args.report if args.report else ROOT/'validation/archive-jni128.json'
    report_path.parent.mkdir(parents=True,exist_ok=True)
    report_path.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
