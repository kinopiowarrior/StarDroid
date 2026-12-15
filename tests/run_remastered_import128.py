#!/usr/bin/env python3
"""Check shared archive transactions and retained Remastered ZIP/folder imports."""
from pathlib import Path
import argparse, hashlib, json, subprocess, tempfile
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--jdk',required=True,type=Path)
    p.add_argument('--asset-root',required=True,type=Path)
    p.add_argument('--report',type=Path,default=ROOT/'validation/remastered-import128.json')
    args=p.parse_args()
    app=ROOT/'app/src/main/java/org/openbw/androidtest'
    core=[app/(n+'.java') for n in ('Hd2SpritePack','RemasteredPack','ZipImportBounds','ArchiveImports','NativeArchive')]
    tests=[ROOT/'tests'/('RemasteredImport'+str(v)+'Test.java') for v in (126,127,128)]
    saf=sorted((ROOT/'tests/remastered_saf126').rglob('*.java'))+[app/'RemasteredDocuments.java']
    sources=core+tests+saf+[Path(__file__).resolve()]
    before={str(f.relative_to(ROOT)):sha(f) for f in sources}
    names=sorted(str(f.relative_to(args.asset_root)) for f in args.asset_root.rglob('*') if f.is_file())
    assert 'main_000.anim' in names,'Choose the normalized native CASC generation'
    with tempfile.TemporaryDirectory(prefix='remastered128-') as temp:
        work=Path(temp);classes=work/'classes';classes.mkdir()
        paths=work/'paths.txt';paths.write_text('\n'.join(names)+'\n')
        commands=[
            [args.jdk/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*core,*tests],
            [args.jdk/'bin/java','-Xmx256m','-cp',classes,'org.openbw.androidtest.RemasteredImport128Test',work/'fixtures',paths],
            [args.jdk/'bin/javac','-encoding','UTF-8','-cp',classes,'-d',classes,*saf],
            [args.jdk/'bin/java','-cp',classes,'org.openbw.androidtest.RemasteredSaf126Test',work/'folder'],
        ]
        output='';folder=None;result=None
        for command in commands:
            run=subprocess.run([str(x) for x in command],capture_output=True,text=True,timeout=240)
            output+=run.stdout+run.stderr
            if run.returncode:raise RuntimeError(output[-20000:])
            for line in run.stdout.splitlines():
                if line.startswith('RESULT '):result=json.loads(line[7:])
                elif line.startswith('{'):folder=json.loads(line)
        assert result and result['passed'] and folder and folder['passed']
        corpus=sha(paths)
    if before!={str(f.relative_to(ROOT)):sha(f) for f in sources}:raise RuntimeError('Import sources changed during validation')
    report={**result,'folderRegression':folder,'sourceSha256':before,'assetPathListSha256':corpus,
        'testCases':[line[5:] for line in output.splitlines() if line.startswith('PASS ')],
        'scope':'Production shared ZIP archive preparation, Remastered transaction/normalization, Data-only archive plus separate build metadata, move-only expanded-file handoff, cancellation/failure rollback, all old ZIP/ZIP64/presentation path tests and SAF folder provider cases. RAR codec/multipart validation is covered separately by native and shared-archive tests. No private game artwork is bundled; physical Android provider UI remains untested.'}
    path=args.report;path.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({k:v for k,v in report.items() if k not in ('sourceSha256','testCases')},indent=2))
if __name__=='__main__':main()
