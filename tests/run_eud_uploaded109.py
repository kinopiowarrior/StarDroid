#!/usr/bin/env python3
"""Assess seven unchanged user maps. Assessment success is not map compatibility.

Strict original-map failures remain per-map failures. Native code and unmodeled
memory are not admitted merely to improve the aggregate. No playthrough claim.
"""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse, datetime, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
MANIFEST=ROOT/'tests/eud_uploaded109_sources.json'
def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def sources():
    suffix={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
    files=sorted(p for d in ('native-engine','native','vendor') for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in suffix)
    files += [Path(__file__),MANIFEST,ROOT/'tests/native_eud_uploaded109.cpp',ROOT/'tests/native_ums_integration89.cpp']
    return {str(p.relative_to(ROOT)):sha(p) for p in files}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',required=True,type=Path)
    p.add_argument('--maps',type=Path,help='Directory containing original basenames; otherwise manifest localPath')
    p.add_argument('--output',type=Path,default=ROOT/'build-native/uploaded109')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-uploaded109.json')
    p.add_argument('--compile-lock',type=Path,default=ROOT/'build-native/compile109.lock')
    p.add_argument('--jobs',type=int,choices=(1,2,3,4),default=2)
    p.add_argument('--timeout',type=int,default=600)
    p.add_argument('--frames',type=int,default=1200)
    p.add_argument('--skip-build',action='store_true')
    p.add_argument('--build-only',action='store_true')
    p.add_argument('--only',type=int,action='append',default=[])
    a=p.parse_args(); out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    exe=out/'native-eud-uploaded109';receipt=out/'native-eud-uploaded109.sources.json'
    manifest=json.loads(MANIFEST.read_text());selected=[x for x in manifest if not a.only or x['index'] in a.only]
    if not selected: raise ValueError('No selected original maps')
    inputs={};paths={}
    for x in selected:
        path=((a.maps/x['filename']) if a.maps else Path(x['localPath'])).resolve()
        if path.stat().st_size!=x['size'] or sha(path)!=x['sha256']: raise ValueError('Original map hash/size mismatch: '+str(path))
        paths[x['index']]=path;inputs[str(path)]=x['sha256']
    for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq'):
        path=(a.data/n).resolve();inputs[str(path)]=sha(path)
    before=sources();steps=[];commands=[]
    def launch(name,command,timeout,cwd=None):
        cmd=list(map(str,command));commands.append(cmd);log=out/(name+'.log');start=time.monotonic()
        if cwd: cwd.mkdir(parents=True,exist_ok=True)
        env={k:v for k,v in os.environ.items() if not k.startswith('UPLOADED109_')}
        with log.open('w') as f:
            try: code=subprocess.run(cmd,cwd=cwd or ROOT,env=env,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
            except subprocess.TimeoutExpired: code=-1;f.write('\nTIMEOUT\n')
        text=log.read_text(errors='replace');summaries=[]
        for line in text.splitlines():
            if line.startswith('RESULT '): summaries.append(json.loads(line[7:]))
        row=dict(name=name,exitCode=code,seconds=round(time.monotonic()-start,3),log=str(log),logSha256=sha(log),summaries=summaries)
        steps.append(row);print(name,code,round(time.monotonic()-start,2),flush=True)
        return row
    built=True
    if a.skip_build:
        if not receipt.exists() or not exe.exists(): raise ValueError('Skip-build requires binary and source receipt')
        old=json.loads(receipt.read_text())
        if old.get('sourceSha256')!=before or old.get('binarySha256')!=sha(exe): raise ValueError('Binary differs from current source closure')
    else:
        a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
        built=launch('build-smacker',['flock',a.compile_lock.resolve(),'gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],2400)['exitCode']==0
        if built:
            built=launch('build-native',['flock',a.compile_lock.resolve(),'g++','-std=c++17','-O1','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')],ROOT/'tests/native_eud_uploaded109.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],3600)['exitCode']==0
        built=built and before==sources()
        if built: receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe),optimization='O1'),indent=2)+'\n')
    binary_before=sha(exe) if exe.exists() else None
    rows=[];recovery_rows=[];control_rows=[];recovery_expected=0
    if built and not a.build_only:
        def run(t):
            x,solo,timing,options,script=t;name='map%d-%s-%s%s%s'%(x['index'],'solo' if solo else 'authored-multiplayer','classic' if timing==1 else 'modern','-recover' if options else '',('-'+script) if script else '')
            row=launch(name,[exe,a.data.resolve(),paths[x['index']],int(solo),timing,240 if options else a.frames,options,*([script] if script else [])],a.timeout,out/(name+'-cwd'))
            summary=row['summaries'][-1] if row['summaries'] else {}
            row.update(index=x['index'],filename=x['filename'],originalMapSha256=x['sha256'],solo=solo,timingProfile=timing,strict=options==0,inputScript=script,summary=summary)
            row['assessmentValid']=summary.get('engineVersion')==109 and summary.get('eudEnabled') is True and ((row['exitCode']==0 and 'frames' in summary) or (row['exitCode']==1 and summary.get('failed') is True and str(summary.get('error','')).startswith('EUD compatibility:') and x['index'] not in (3,5)))
            row['startupCompleted']=row['exitCode']==0
            row['boundedCompatibilityPassed']=options==0 and row['exitCode']==0 and summary.get('mapCompatibilityPassed') is True
            return row
        with ThreadPoolExecutor(max_workers=a.jobs) as pool:
            rows=list(pool.map(run,[(x,solo,timing,0,'') for x in selected for solo in (False,True) for timing in (1,2)]))
        failed={r['index'] for r in rows if r['exitCode']==1 and r['assessmentValid']}
        recovery_expected=len(failed)
        with ThreadPoolExecutor(max_workers=a.jobs) as pool:
            recovery_rows=list(pool.map(run,[(x,False,1,1,'') for x in selected if x['index'] in failed]))
        if any(r['index']==0 and not r['solo'] and r['timingProfile']==1 and r['exitCode']==0 and not r['summary'].get('outcome') for r in rows):
            control_rows=[run((next(x for x in selected if x['index']==0),False,1,0,'under-n'))]
        if any(r['index']==4 and not r['solo'] and r['timingProfile']==1 and r['exitCode']==0 and not r['summary'].get('outcome') for r in rows):
            control_rows.append(run((next(x for x in selected if x['index']==4),False,1,0,'house-inspect')))
        if any(r['index']==6 and not r['solo'] and r['timingProfile']==1 and r['exitCode']==0 and not r['summary'].get('outcome') for r in rows):
            control_rows.append(run((next(x for x in selected if x['index']==6),False,1,0,'defmix-start')))
        if any(r['index']==1 and not r['solo'] and r['timingProfile']==1 and r['exitCode']==0 and not r['summary'].get('outcome') for r in rows):
            control_rows.append(run((next(x for x in selected if x['index']==1),False,1,0,'survival-help')))
    stable=before==sources() and binary_before==(sha(exe) if exe.exists() else None);unchanged=all(sha(path)==h for path,h in inputs.items());binary=sha(exe) if exe.exists() else None
    complete=built and (a.build_only or (len(rows)==len(selected)*4 and len(recovery_rows)==recovery_expected))
    assessment=complete and stable and unchanged and (a.build_only or all(r['assessmentValid'] for r in rows+recovery_rows+control_rows))
    maps=[]
    for x in selected:
        rs=[r for r in rows if r['index']==x['index']]
        maps.append(dict(index=x['index'],filename=x['filename'],originalMapSha256=x['sha256'],eudDetected=all(r['summary'].get('eudEnabled') is True for r in rs) if rs else None,boundedCompatibilityPassed=bool(rs) and all(r['boundedCompatibilityPassed'] for r in rs),fullPlaythrough=False,runs=rs))
    report=dict(build=109,testedBuild=109,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=assessment,assessmentPassed=assessment,assessmentOnly=True,evidenceOnly=True,allMapsCompatible=bool(maps) and all(x['boundedCompatibilityPassed'] for x in maps),complete=complete,buildOnly=a.build_only,mapCount=len(selected),eudMapCount=sum(x['eudDetected'] is True for x in maps),ordinaryUmsMapCount=sum(x['eudDetected'] is False for x in maps),strictContexts=len(rows),targetedRecoveryContexts=len(recovery_rows),recoveryRuns=recovery_rows,additionalControlRuns=control_rows,requestedFrames=a.frames,sourceSha256=before,inputSha256=inputs,binarySha256=binary,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,commands=commands,steps=[s for s in steps if s['name'].startswith('build-')],maps=maps,limits=['Passed means complete current-build assessment with pinned sources and original inputs; it does not mean every map is compatible.','Original map archives and compiled payloads remain unchanged.','Unsupported writes and native machine-code payloads remain strict failures.','Authored multiplayer uses all original human slots with other peers idle, not physical multi-device networking.','Bounded startup and control checks are not full map playthroughs.','Recovery-mode continuation is not map compatibility.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
    print(json.dumps({k:report[k] for k in ('passed','assessmentPassed','allMapsCompatible','complete','mapCount','strictContexts')}))
    return 0 if assessment else 1
if __name__=='__main__': raise SystemExit(main())
