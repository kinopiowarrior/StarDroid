#!/usr/bin/env python3
"""Check the actual two supplied map packs through production Java import code."""
import argparse, hashlib, json, subprocess
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--maps',type=Path,required=True)
    p.add_argument('--java-home',type=Path,required=True)
    p.add_argument('packs',type=Path,nargs=2)
    a=p.parse_args();out=ROOT/'build-native/eud96-import';out.mkdir(parents=True,exist_ok=True)
    src=ROOT/'app/src/main/java/org/openbw/androidtest'
    files=[src/(n+'.java') for n in ('NativeMapInfo','NativeMapCheck','NativeMaps','GameDataOperation','MapImportState','MapImportTask')]
    files+=[ROOT/'tests/EudPacks96Test.java',Path(__file__)]
    before={str(x.relative_to(ROOT)):sha(x) for x in files}
    inputs={str(x.resolve()):sha(x) for x in [*a.packs,*sorted(a.maps.glob('*.scx')),*sorted(a.maps.glob('*.chk'))]}
    commands=[[str(a.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-d',str(out),*map(str,files[:-1])],
        [str(a.java_home/'bin/java'),'-cp',str(out),'org.openbw.androidtest.EudPacks96Test',str(a.maps.resolve()),*map(lambda x:str(x.resolve()),a.packs)]]
    runs=[]
    for command in commands:
        r=subprocess.run(command,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=120)
        print(r.stdout,end='');runs.append(dict(command=command,exitCode=r.returncode,output=r.stdout))
        if r.returncode:break
    report=dict(build=96,passed=len(runs)==2 and all(r['exitCode']==0 for r in runs),
        sourceSha256=before,inputSha256=inputs,steps=runs,
        limits=['Host Java execution; native MPQ extraction is exercised separately by the map runtime suite.',
                'This checks import, metadata, completion and byte preservation, not gameplay compatibility.'])
    report['sourcesUnchangedDuringRun']=before=={str(x.relative_to(ROOT)):sha(x) for x in files}
    report['originalInputsUnchangedDuringRun']=all(sha(Path(x))==h for x,h in inputs.items())
    report['passed'] &= report['sourcesUnchangedDuringRun'] and report['originalInputsUnchangedDuringRun']
    (ROOT/'validation/eud-packs96.json').write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
