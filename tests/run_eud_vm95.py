#!/usr/bin/env python3
"""Build and run the original EUD VM fixtures against production runtime code."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def snapshot():
    files=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native').rglob('*.h')),
        *sorted((ROOT/'native').rglob('*.cpp')),Path(__file__),ROOT/'tests/native_eud_vm95.cpp',
        ROOT/'tests/create_eud_vm95.py',ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/create_ums_fixtures89.py',
        ROOT/'tests/EudAdmission95Test.java',ROOT/'app/src/main/java/org/openbw/androidtest/NativeMapInfo.java']
    return{str(p.relative_to(ROOT)):sha(p)for p in files}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',required=True,type=Path)
    p.add_argument('--java-home',type=Path,help='Also validate the production Java EUD admission metadata scanner')
    p.add_argument('--output',type=Path,default=ROOT/'build-native/eud95-vm')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-vm95.json');p.add_argument('--skip-build',action='store_true')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);exe=out/'native-eud-vm95';fixtures=out/'fixtures'
    before=snapshot();inputs={str((a.data/n).resolve()):sha(a.data/n)for n in('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')};results=[];commands=[]
    def run(name,cmd,timeout=900):
        cmd=list(map(str,cmd));commands.append(cmd);started=time.monotonic();path=Path(cmd[0])
        if path.is_file():path.chmod(path.stat().st_mode|0o111)
        try:
            r=subprocess.run(cmd,cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout);code,text=r.returncode,r.stdout
        except subprocess.TimeoutExpired as e:
            code=-1;text=(e.stdout.decode('utf-8','replace')if isinstance(e.stdout,bytes)else(e.stdout or''))+'\nTIMEOUT\n'
        log=out/(name+'.log');log.write_text(text);row=dict(name=name,exitCode=code,passed=code==0,seconds=round(time.monotonic()-started,3),log=log.name,logSha256=sha(log))
        for line in text.splitlines():
            if line.startswith('RESULT '):row['summary']=json.loads(line[7:])
        results.append(row);print(name,code,flush=True)
        if code:print(text[-8000:],flush=True)
        elif name=='vm':print(text,flush=True)
        return code==0
    okay=run('fixtures',[os.environ.get('PYTHON','python3'),ROOT/'tests/create_eud_vm95.py','--output-dir',fixtures])
    metadata=False
    if okay and a.java_home:
        java=out/'java';java.mkdir(exist_ok=True)
        okay=run('metadata-build',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',java,
            ROOT/'app/src/main/java/org/openbw/androidtest/NativeMapInfo.java',ROOT/'tests/EudAdmission95Test.java'])
        if okay:okay=run('metadata',[a.java_home/'bin/java','-cp',java,'org.openbw.androidtest.EudAdmission95Test',
            fixtures/'eud95-detect-disabled-zero.chk',fixtures/'eud95-detect-zero-stop.chk'])
        metadata=okay
    if okay and not a.skip_build:okay=run('build-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
    if okay and not a.skip_build:okay=run('build-native',['g++','-std=c++17','-O1','-g1','-rdynamic','-pthread',
        '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in('','ui','web')],
        ROOT/'tests/native_eud_vm95.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
    binary=sha(exe)if exe.exists()else None
    if okay:okay=run('vm',[exe,a.data.resolve(),fixtures],300)
    stable=before==snapshot()and(binary==sha(exe)if exe.exists()else binary is None);unchanged=all(sha(p)==h for p,h in inputs.items())
    report=dict(build=95,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged,
        sourceSha256=before,sourcesUnchangedDuringRun=stable,inputSha256=inputs,originalInputsUnchangedDuringRun=unchanged,
        buildSkipped=a.skip_build,binarySha256=binary,metadataVerified=metadata,commands=commands,results=results,
        fixtureManifest=json.loads((fixtures/'fixtures.json').read_text())if(fixtures/'fixtures.json').exists()else[],
        limits=['Generated fixtures are original CC0 scenarios, independent of downloaded user map payloads.',
            'Host production-engine tests do not claim physical Android testing or every existing EUD extension.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({k:report[k]for k in('passed','sourcesUnchangedDuringRun','originalInputsUnchangedDuringRun')}));return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
