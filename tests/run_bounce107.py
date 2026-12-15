#!/usr/bin/env python3
"""Bind Bounce's unchanged-map placement boundary to cached-query/skip evidence."""
from pathlib import Path
import argparse,datetime,hashlib,json,shutil,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
MAP_SHA='24daadfbf7c6f0464d3fda59f5af40ced250451dedefba8494ce4123a89fc7f2'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources(root):
    suffix={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
    paths=[p for folder in ('native','native-engine','vendor') for p in (root/folder).rglob('*') if p.is_file() and p.suffix in suffix]
    paths += [root/'tests'/n for n in ('run_bounce107.py','instrument_bounce107.py','native_bounce107.cpp','native_ums_integration89.cpp','inspect_eud_placement105.py','eud_placement105_reference.json')]
    return {str(p.relative_to(root)):sha(p) for p in sorted(set(paths))}
def validate_stall(s):
    assert s['direction']=='right' and s['frame']==10 and s['blockerType']==47
    assert s['blockerPosition']==[752,6928] and s['cachedBounds']==[740,6916,763,6939]
    assert s['pendingType']==67 and s['pendingDimensions']==[16,16,15,15] and s['candidateAxis']==776
    assert s['liveDimensions']==[1,1,0,0] and s['query']==[760,6920,791,6951]
    # Transcribe only the membership and live-edge predicates from pinned
    # 0x4308A0. This is static arithmetic evidence, not retail execution.
    q=s['query'];cache=s['cachedBounds'];pos=s['blockerPosition'];d=s['liveDimensions']
    ex=q[2]-q[0]+1<s['maxWidth'];ey=q[3]-q[1]+1<s['maxHeight']
    endx=q[0]+s['maxWidth']-1 if ex else q[2]
    endy=q[1]+s['maxHeight']-1 if ey else q[3]
    xmember=any(q[0]<=v<endx for v in (cache[0],cache[2]))
    ymember=any(q[1]<=v<endy for v in (cache[1],cache[3]))
    admitted=xmember and ymember and (not ex or pos[0]-d[0]<=q[2]) and (not ey or pos[1]-d[1]<=q[3])
    raw=pos[0]+d[2]+1-q[0]
    center=q[0]+s['pendingDimensions'][0];assert center==s['candidateAxis']
    aligned=raw+((8-((center+raw)&7))&7)
    assert admitted and raw==-7 and aligned==s['alignedStep']==0
    return dict(cachedXMember=xmember,cachedYMember=ymember,expandedX=ex,expandedY=ey,retailQueryAdmitsWitness=admitted,rawRightSkip=raw,alignedRightSkip=aligned,staticArithmeticOnly=True)
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--map',type=Path,required=True);p.add_argument('--retail-exe',type=Path,required=True);p.add_argument('--compile-lock',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/bounce107');p.add_argument('--report',type=Path,default=ROOT/'validation/bounce-diagnostic107.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
    assert sha(a.map)==MAP_SHA,'Original Bounce differs'
    assert 'BOUNCE107_STALL' not in (ROOT/'native-engine/bwgame.h').read_text(),'Production is instrumented'
    before=sources(ROOT);inputs={str(x.resolve()):sha(x) for x in [a.map,a.retail_exe,*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]}
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);snapshot=out/'snapshot';exe=out/'native-bounce107';receipt=out/'compiled-sources.json';steps=[]
    def run(name,cmd,timeout=1200):
        cmd=list(map(str,cmd));started=time.monotonic();log=out/(name+'.log')
        with log.open('w') as f:
            try:code=subprocess.run(cmd,cwd=snapshot,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
            except subprocess.TimeoutExpired:code=-1;f.write('\nTIMEOUT\n')
        text=log.read_text();row=dict(name=name,command=cmd,exitCode=code,passed=code==0,seconds=round(time.monotonic()-started,3),log=log.name,logSha256=sha(log))
        row['stalls']=[json.loads(x.split(' ',1)[1]) for x in text.splitlines() if x.startswith('BOUNCE107_STALL ')]
        for line in text.splitlines():
            if line.startswith('RESULT '):row['summary']=json.loads(line[7:])
        if name.startswith('original-') and code==0:
            try:
                assert len(row['stalls'])==2 and row['stalls'][0]==row['stalls'][1]
                row['staticRetailArithmetic']=validate_stall(row['stalls'][0]);s=row['summary']
                assert s['engineVersion']==107 and s['diagnosticPassed'] is True and s['mapCompatibilityPassed'] is False and s['restoredBoundaryIdentical'] is True
            except (KeyError,AssertionError) as e:row['passed']=False;row['error']='Original-map diagnostic contract differs: '+str(e)
        steps.append(row);print(name,'PASS' if row['passed'] else 'FAIL',flush=True)
        if not row['passed']:print(text[-6000:],flush=True)
        return row['passed']
    if a.skip_build:
        saved=json.loads(receipt.read_text());assert saved['sourceSha256']==before and saved['binarySha256']==sha(exe) and saved['diagnosticSourceSha256']==sources(snapshot),'Compiled diagnostic sources differ';diagnostic=saved['diagnosticSourceSha256'];okay=True
    else:
        if snapshot.exists():shutil.rmtree(snapshot)
        snapshot.mkdir()
        for folder in ('native','native-engine','vendor'):shutil.copytree(ROOT/folder,snapshot/folder)
        (snapshot/'tests').mkdir()
        for rel in before:
            if rel.startswith('tests/'):shutil.copyfile(ROOT/rel,snapshot/rel)
        okay=run('instrument',['python3',snapshot/'tests/instrument_bounce107.py','--engine',snapshot/'native-engine/bwgame.h'])
        diagnostic=sources(snapshot)
        if okay:okay=run('build-smacker',['flock',a.compile_lock,'gcc','-O0','-c',snapshot/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        if okay:okay=run('build-native',['flock',a.compile_lock,'g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(snapshot/'native-engine'/s) for s in ('','ui','web')],snapshot/'tests/native_bounce107.cpp',snapshot/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
        if okay:receipt.write_text(json.dumps(dict(sourceSha256=before,diagnosticSourceSha256=diagnostic,binarySha256=sha(exe)),indent=2)+'\n')
    if okay:
        for timing in (1,2):
            for mode in ('occupied','solo','lan'):okay=run(f'original-{mode}-{timing}',[exe,a.data.resolve(),a.map.resolve(),timing,mode],180) and okay
        okay=run('retail',['python3',snapshot/'tests/inspect_eud_placement105.py','--exe',a.retail_exe.resolve()]) and okay
    stable=before==sources(ROOT);diagnostic_stable=diagnostic==sources(snapshot);input_stable=all(sha(k)==v for k,v in inputs.items())
    report=dict(build=107,passed=okay and stable and diagnostic_stable and input_stable,diagnosticOnly=True,mapCompatibilityPassed=False,productionModified=False,observationOnlyHooks=True,sourceSha256=before,diagnosticSourceSha256=diagnostic,inputSha256=inputs,binarySha256=sha(exe) if exe.exists() else None,sourcesUnchangedDuringRun=stable,diagnosticSourcesUnchangedDuringRun=diagnostic_stable,originalInputsUnchangedDuringRun=input_stable,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),steps=steps,limits=['This is a reproduced rejection and static retail arithmetic witness, not a playable-map pass.','The exact original map has not been executed successfully in an original client; intended client/version and alternate behavior remain unverified.','Only startup prefix save/replay is tested. No ball controls, full playthrough, Android device or physical network test is claimed.','No DAT reinsertion, alternate collision policy, ignored placement, rewritten trigger or special-cased map behavior is introduced.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
