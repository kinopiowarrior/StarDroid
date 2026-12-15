#!/usr/bin/env python3
"""Unchanged Poker original: visible controls, Scarab card exchange, save/replay."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse, datetime, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
MAP_SHA='15b3cf630f6aff4706d644dd39e89876d8b353d837c7579cfcf05c090fff9f37'
def sha(p): return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
    suffix={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
    files=[p for d in ('native-engine','native','vendor') for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in suffix]
    files += [Path(__file__),ROOT/'tests/native_poker111.cpp',ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/eud_poker110_sources.json']
    return {str(p.relative_to(ROOT)):sha(p) for p in sorted(files)}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--map',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/poker111');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-poker111.json')
    p.add_argument('--compile-lock',type=Path,required=True);p.add_argument('--skip-build',action='store_true');p.add_argument('--build-only',action='store_true');a=p.parse_args()
    assert sha(a.map)==MAP_SHA,'Original Poker map changed';out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
    before=sources();inputs={str(a.map.resolve()):MAP_SHA,**{str((a.data/n).resolve()):sha(a.data/n) for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}}
    exe=out/'native-poker111';receipt=out/'binary-sources.json';steps=[]
    def run(name,cmd,timeout=1800):
        work=out/name;work.mkdir(exist_ok=True);log=work/'run.log';start=time.monotonic()
        env=os.environ.copy()
        if name.startswith('timing'):
            env['UMS89_CAPTURE']=str(work/'capture.ppm');env['POKER111_CARD']=str(work/'banner-card.tsv')
        with log.open('w') as f:
            try: code=subprocess.run(list(map(str,cmd)),cwd=work,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
            except subprocess.TimeoutExpired: code=-1;f.write('\nTIMEOUT\n')
        rows=[json.loads(line[7:]) for line in log.read_text(errors='replace').splitlines() if line.startswith('RESULT ')]
        row=dict(name=name,exitCode=code,seconds=round(time.monotonic()-start,2),summary=rows[-1] if rows else {},log=str(log),logSha256=sha(log));print(name,code,flush=True)
        if (work/'capture.ppm').is_file(): row.update(capture=str(work/'capture.ppm'),captureSha256=sha(work/'capture.ppm'))
        if (work/'banner-card.tsv').is_file(): row.update(bannerCard=str(work/'banner-card.tsv'),bannerCardSha256=sha(work/'banner-card.tsv'))
        if code: print(log.read_text(errors='replace')[-2500:],flush=True)
        return row
    built=True
    if a.skip_build:
        old=json.loads(receipt.read_text());assert old['sources']==before and old['binary']==sha(exe),'Stale Poker binary'
    else:
        steps.append(run('compile-smacker',['flock',a.compile_lock.resolve(),'gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']))
        if steps[-1]['exitCode']==0: steps.append(run('compile-native',['flock',a.compile_lock.resolve(),'g++','-std=c++17','-O1','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')],ROOT/'tests/native_poker111.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],3600))
        built=all(x['exitCode']==0 for x in steps) and before==sources()
        if built: receipt.write_text(json.dumps(dict(sources=before,binary=sha(exe)),indent=2)+'\n')
    runs=[]
    if built and not a.build_only:
        def context(t):
            timing,input=t;row=run(f'timing{timing}-input{input}',[exe,a.data.resolve(),a.map.resolve(),timing,input]);row.update(timingProfile=timing,inputEnabled=bool(input));return row
        with ThreadPoolExecutor(max_workers=2) as pool:runs=list(pool.map(context,[(t,i) for t in (1,2) for i in (0,1)]))
    stable=before==sources();unchanged=all(sha(path)==value for path,value in inputs.items())
    passed=built and not a.build_only and stable and unchanged and len(runs)==4 and all(r['exitCode']==0 and r['summary'].get('passed') is True and r['summary'].get('engineVersion')==111 for r in runs)
    report=dict(build=111,passed=passed,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourceSha256=before,inputSha256=inputs,binary=str(exe),binarySha256=sha(exe) if exe.exists() else None,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,steps=steps,runs=runs,mapCount=1,strictContexts=4,fullPlaythrough=False,limits=['Unchanged Poker original; Banner Mind Control card/targeting, five visible Reavers and first-card exchange, not a complete win.','Host native tests do not establish physical Android input or multi-phone radio behavior.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if passed or (a.build_only and built) else 1
if __name__=='__main__':raise SystemExit(main())
