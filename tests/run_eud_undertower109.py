#!/usr/bin/env python3
"""Assess original UnderTower Q→N controls; a bounded result is not a playthrough."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
MANIFEST=ROOT/'tests/eud_uploaded109_sources.json'
def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def sources():
    suffix={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
    files=sorted(p for d in ('native-engine','native','vendor') for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in suffix)
    files += [Path(__file__),MANIFEST,ROOT/'tests/native_eud_undertower109.cpp',ROOT/'tests/native_ums_integration89.cpp']
    return {str(p.relative_to(ROOT)):sha(p) for p in files}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',type=Path,required=True)
    p.add_argument('--map',type=Path)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/undertower109')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-undertower109.json')
    p.add_argument('--compile-lock',type=Path,required=True)
    p.add_argument('--timeout',type=int,default=900)
    p.add_argument('--frames',type=int,default=1200)
    p.add_argument('--skip-build',action='store_true')
    p.add_argument('--diagnostic',action='store_true',help='Only Q→N Classic; never a complete acceptance receipt')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    x=next(x for x in json.loads(MANIFEST.read_text()) if x['index']==0);path=(a.map or Path(x['localPath'])).resolve()
    if path.stat().st_size!=x['size'] or sha(path)!=x['sha256']:raise ValueError('Original UnderTower archive changed')
    inputs={str(path):x['sha256']}
    for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq'):
        f=(a.data/name).resolve();inputs[str(f)]=sha(f)
    before=sources();exe=out/'native-eud-undertower109';receipt=out/'sources.json';steps=[];commands=[]
    def run(name,command,timeout):
        command=list(map(str,command));commands.append(command);log=out/(name+'.log');cwd=out/(name+'-cwd');cwd.mkdir(exist_ok=True);start=time.monotonic()
        env={k:v for k,v in os.environ.items() if not k.startswith(('UPLOADED109_','UMS89_'))}
        with log.open('w') as f:
            try:code=subprocess.run(command,cwd=cwd,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
            except subprocess.TimeoutExpired:code=-1;f.write('\nTIMEOUT\n')
        summaries=[json.loads(line[7:]) for line in log.read_text(errors='replace').splitlines() if line.startswith('RESULT ')]
        row=dict(name=name,exitCode=code,seconds=round(time.monotonic()-start,3),log=str(log),logSha256=sha(log),summary=summaries[-1] if summaries else {})
        steps.append(row);print(name,code,row['seconds'],flush=True);return row
    built=True
    if a.skip_build:
        old=json.loads(receipt.read_text())
        if old.get('sourceSha256')!=before or old.get('binarySha256')!=sha(exe):raise ValueError('Binary differs from current source closure')
    else:
        a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
        built=run('build-smacker',['flock',a.compile_lock.resolve(),'gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],2400)['exitCode']==0
        if built:built=run('build-native',['flock',a.compile_lock.resolve(),'g++','-std=c++17','-O1','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')],ROOT/'tests/native_eud_undertower109.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],3600)['exitCode']==0
        built=built and before==sources()
        if built:receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe)),indent=2)+'\n')
    binary=sha(exe) if exe.exists() else None;rows=[]
    if built:
        contexts=[(1,'qn')] if a.diagnostic else [(t,s) for t in (1,2) for s in ('qn','q','idle')]
        for timing,script in contexts:
            row=run(('classic' if timing==1 else 'modern')+'-'+script,[exe,a.data.resolve(),path,timing,a.frames,script],a.timeout)
            row.update(timingProfile=timing,inputScript=script);rows.append(row)
    stable=before==sources() and binary==(sha(exe) if exe.exists() else None);unchanged=all(sha(p)==h for p,h in inputs.items())
    valid=built and len(rows)==(1 if a.diagnostic else 6) and all(r['exitCode']==0 and r['summary'].get('engineVersion')==109 and r['summary'].get('eudEnabled') is True and r['summary'].get('frames')==a.frames and r['summary'].get('saveContinuationVerified')==1 and r['summary'].get('replayVerified')==1 for r in rows)
    positive=all(r['summary'].get('boundedCompatibilityPassed')==1 for r in rows if r['inputScript']=='qn') and any(r['inputScript']=='qn' for r in rows)
    controls=all((r['summary'].get('difficultyMenu')==1 and r['summary'].get('tutorialMenu')==0 and r['summary'].get('roundOneText')==0) if r['inputScript']=='idle' else (r['summary'].get('tutorialMenu')==1 and r['summary'].get('tutorialDismissed')==0 and r['summary'].get('roundOneText')==0) for r in rows if r['inputScript']!='qn')
    assessment=valid and stable and unchanged
    report=dict(build=109,testedBuild=109,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=assessment,assessmentPassed=assessment,assessmentOnly=True,complete=not a.diagnostic and len(rows)==6,diagnosticOnly=a.diagnostic,boundedCompatibilityPassed=assessment and not a.diagnostic and positive and controls,fullPlaythrough=False,originalMapSha256=x['sha256'],originalChkSha256=x['chkSha256'],sourceSha256=before,inputSha256=inputs,binarySha256=binary,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,requestedFrames=a.frames,runs=rows,buildSteps=[s for s in steps if s['name'].startswith('build-')],commands=commands,limits=['Original map archive and compiled payload remain unchanged.','Authored multiplayer preserves all original human slots; other human peers are idle.','Assessment completion and bounded menu/control evidence are distinct from full map compatibility.','Q selects and confirms Easy, then selects and confirms X1 speed only at their live menus; N is sent only at the tutorial menu.','Omitted-input controls distinguish selected difficulty and tutorial skipping from idle bootstrap. Round1/wave combat is not required or claimed; the original control assertion verifies tutorial skipping and native group1 recall.','No recovery option, unsupported-memory bypass, or direct scenario-state mutation is used.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n');print(json.dumps({k:report[k] for k in ('passed','complete','boundedCompatibilityPassed')}));return 0 if assessment else 1
if __name__=='__main__':raise SystemExit(main())
