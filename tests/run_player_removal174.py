#!/usr/bin/env python3
"""Build and source-bind controlled owner-removal regressions using external assets."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess, time

ROOT=Path(__file__).resolve().parents[1]
def sha(path):
    h=hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda:stream.read(1024*1024),b''):h.update(block)
    return h.hexdigest()
def sources():
    suffix={'.h','.hpp','.hxx','.c','.cc','.cpp','.cxx','.inc','.ipp','.inl','.def'}
    files={p for d in ('native-engine','native','vendor') for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in suffix}
    files.update(ROOT/n for n in ('tests/native_player_removal174.cpp','tests/run_player_removal174.py','scripts/prepare_native.py','patches/native-player-removal174.patch'))
    return {str(p.relative_to(ROOT)):sha(p) for p in sorted(files)}
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data',type=Path,required=True)
    parser.add_argument('--campaign',type=Path,required=True)
    args=parser.parse_args();args.data=args.data.resolve();args.campaign=args.campaign.resolve()
    out=ROOT/'build-native/player-removal174';out.mkdir(parents=True,exist_ok=True)
    exe=out/'native-player-removal174';before=sources()
    assets={str(p):sha(p) for p in [*[args.data/n for n in ('STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq')],args.campaign]}
    commands=[['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')],
      [os.environ.get('CXX','g++'),'-std=c++17','-O0','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
       *['-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')],str(ROOT/'tests/native_player_removal174.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(exe)],
      [str(exe),str(args.data),str(args.campaign)]]
    steps=[]
    for name,command in zip(('smacker','build','run'),commands):
        start=time.monotonic();log=out/(name+'.log')
        with log.open('w') as stream:
            try:code=subprocess.run(command,cwd=ROOT,stdout=stream,stderr=subprocess.STDOUT,timeout=600).returncode
            except subprocess.TimeoutExpired:code=-1;stream.write('\nTIMEOUT\n')
        steps.append({'name':name,'exitCode':code,'seconds':round(time.monotonic()-start,3),'logSha256':sha(log)})
        print(name,code,flush=True)
        if code:
            print(log.read_text(errors='replace')[-5000:]);break
    lines=(out/'run.log').read_text(errors='replace').splitlines() if len(steps)==3 else []
    results=[json.loads(line[7:]) for line in lines if line.startswith('RESULT ')]
    summary=results[-1] if results else {}
    stable=before==sources();assets_stable=all(sha(p)==h for p,h in assets.items())
    passed=len(steps)==3 and all(s['exitCode']==0 for s in steps) and summary.get('passed') is True and stable and assets_stable
    report={'passed':passed,'build':174,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),
      'sourceSha256':before,'inputSha256':assets,'sourceStableDuringRun':stable,'inputsStableDuringRun':assets_stable,
      'binarySha256':sha(exe) if exe.exists() else None,'commands':commands,'steps':steps,'summary':summary,
      'scope':'Controlled original-unit-data owner-removal cases: Goliath and Tank turrets, silo missile links, owner-list order permutations, direct removal/leave/drop, unit identity/count conservation, unrelated owners, empty and neutral owner lists.',
      'limitations':['No physical Android or live multiplayer radio test.','Controlled fixture creates units and reorders same-owner lists to exercise removal; no full mission playthrough.','Campaign trigger and outcome continuation are covered separately by norad174.']}
    (ROOT/'validation/player-removal174.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':passed,'summary':summary}));return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
