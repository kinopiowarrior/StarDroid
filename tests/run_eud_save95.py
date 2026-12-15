#!/usr/bin/env python3
"""Fresh-build EUD snapshot/replay tests with an independent build94 save."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def sources(root):
    paths=[*list((root/'native').rglob('*.h')),*list((root/'native').rglob('*.cpp')),
           *list((root/'native-engine').rglob('*.h')),*list((root/'native-engine/web').glob('*.cpp'))]
    if root==ROOT:
        paths += [ROOT/'tests'/f for f in ('run_eud_save95.py','native_eud_save95.cpp','native_eud95_legacy.cpp','create_eud_save95.py','create_ums_fixtures89.py')]
    return {str(p.relative_to(root)):sha(p)for p in sorted(paths)}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',required=True,type=Path)
    p.add_argument('--baseline94',type=Path,default=ROOT.parent/'StarDroid-1.1.1-UMS-test94')
    p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-save95')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-save95.json')
    p.add_argument('--skip-build',action='store_true')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    baseline=a.baseline94.resolve();data=a.data.resolve();before=sources(ROOT);old_before=sources(baseline)
    files=[data/f for f in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]
    ordinary=ROOT/'app/src/main/assets/native/weave.scx';files.append(ordinary)
    inputs={str(f):sha(f)for f in files};commands=[];results=[];complete=False
    def run(name,command,timeout=900):
        cmd=list(map(str,command));commands.append(cmd)
        exe=Path(cmd[0]);
        if exe.is_file()and not os.access(exe,os.X_OK):exe.chmod(exe.stat().st_mode|0o111)
        try:
            r=subprocess.run(cmd,cwd=ROOT,text=True,capture_output=True,timeout=timeout)
            code,output=r.returncode,r.stdout+r.stderr
        except subprocess.TimeoutExpired as e:
            decode=lambda v:v.decode('utf-8','replace')if isinstance(v,bytes)else(v or '')
            code,output=-1,decode(e.stdout)+decode(e.stderr)+f'\nFAIL timed out after {timeout} seconds\n'
        log=out/(name+'.log');log.write_text(output)
        good=code==0;results.append(dict(name=name,passed=good,exitCode=code,log=str(log),summary=[s for s in output.splitlines()if s.startswith(('PASS','FAIL'))]))
        print(('PASS 'if good else 'FAIL ')+name,flush=True)
        if not good:raise RuntimeError(output[-8000:])
    try:
        run('fixture',[sys.executable,ROOT/'tests/create_eud_save95.py',out/'eud-save95.scx'])
        if not a.skip_build:
            flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
            includes=lambda root:['-I'+str(root/'native-engine'/p)for p in ('','ui','web')]
            run('smacker-build',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
            run('baseline-build',['g++',*flags,*includes(baseline),'-DSTARDROID_BASELINE_RUNTIME="'+str(baseline/'native/runtime.cpp')+'"',ROOT/'tests/native_eud95_legacy.cpp',baseline/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'legacy'])
            run('candidate-build',['g++',*flags,*includes(ROOT),ROOT/'tests/native_eud_save95.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'current'])
        run('baseline-export',[out/'legacy',data,ordinary,out/'source94.save'])
        run('native',[out/'current',data,ordinary,out/'eud-save95.scx',out/'source94.save'])
        complete=True
    finally:
        source_stable=before==sources(ROOT);baseline_stable=old_before==sources(baseline)
        input_stable=all(sha(Path(path))==digest for path,digest in inputs.items())
        report=dict(build=95,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=complete and source_stable and baseline_stable and input_stable,
                    complete=complete,sourcesUnchangedDuringRun=source_stable,untouched94BaselineUnchanged=baseline_stable,originalArchivesUnchanged=input_stable,
                    buildSkipped=a.skip_build,commands=commands,results=results,sourceSha256=before,baseline94SourceSha256=old_before,inputSha256=inputs,
                    artifactSha256={f:sha(out/f)for f in ('legacy','current','eud-save95.scx','source94.save','source94.save.continuation')if(out/f).exists()},
                    scope='Independent unchanged-build94 schema7 import and240-frame continuation; schema8 packed8MB VM snapshot; DAT/text/button/requirement/Flingy-table rewind and expansion/Flingy baseline identity; stable live Flingy pointers and repeated-map isolation; AI transport-control hashing, snapshot rewind and legacy enabled defaults; exact save continuation; malformed snapshot and incomplete multiplayer-turn atomic rejection; transient destructive-read recovery; exact local camera-collector resume at framezero, after VM initialization and pending pan; authored-edge/guest camera feedback prevention; EUD supply display and location-name hashing; bounded EUD command admission; every-frame recorded EUD input replay parity.',
                    limitations=['Host simulation with caller-owned game data; no physical Android test.','Original generated fixture validates supported EUD operations; broader unchanged-map progression is reported separately.'])
        a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
