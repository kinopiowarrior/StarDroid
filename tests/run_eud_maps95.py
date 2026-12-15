#!/usr/bin/env python3
"""Run unchanged EUD maps, including authored controls and exact replay checks.

Unsupported-capability results remain failures to run that map and are never
counted as playable. A full inventory can complete even when some maps fail.
"""
from pathlib import Path
import argparse, collections, datetime, hashlib, json, os, subprocess, time
from audit_eud_corpus95 import IDS, ENDWAR
from eud_classification95 import classify_failure

ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def source_snapshot():
    files=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native').rglob('*.h')),
           *sorted((ROOT/'native').rglob('*.cpp')),Path(__file__),ROOT/'tests/native_eud_maps95.cpp',
           ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/audit_eud_corpus95.py',
           ROOT/'tests/ums_corpus92_sources.json',ROOT/'tests/eud_classification95.py']
    return {str(p.relative_to(ROOT)):sha(p)for p in files}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',type=Path,required=True)
    p.add_argument('--corpus-dir',type=Path,required=True)
    p.add_argument('--endwar',type=Path)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/eud95-maps')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-maps95.json')
    p.add_argument('--skip-build',action='store_true')
    p.add_argument('--exe',type=Path)
    p.add_argument('--frames',type=int,default=6000)
    p.add_argument('--timeout',type=int,default=360)
    p.add_argument('--only',action='append',default=[],help='Map IDs to run; omitted means all6originalEUDfixtures')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    sources=source_snapshot();exe=a.exe.resolve()if a.exe else out/'native-eud-maps95';results=[];commands=[]
    pool=json.loads((ROOT/'tests/ums_corpus92_sources.json').read_text())['maps']
    maps=[dict(x,path=(a.corpus_dir/x['filename']).resolve())for x in pool if x['id'] in IDS and(not a.only or x['id']in a.only)]
    if a.endwar and(not a.only or ENDWAR['id']in a.only):maps.append(dict(ENDWAR,path=a.endwar.resolve()))
    if not maps:raise ValueError('No matching original EUD maps')
    inputs={str(m['path']):sha(m['path'])for m in maps}
    for m in maps:
        if inputs[str(m['path'])]!=m['sha256']:raise ValueError('Original archive changed: '+str(m['path']))
    for name in('StarDat.mpq','BrooDat.mpq','patch_rt.mpq'):
        path=(a.data/name).resolve();inputs[str(path)]=sha(path)
    def launch(name,command,timeout):
        command=list(map(str,command));commands.append(command);started=time.monotonic()
        executable=Path(command[0])
        if executable.is_file():executable.chmod(executable.stat().st_mode|0o111)
        try:
            r=subprocess.run(command,cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout)
            code,text=r.returncode,r.stdout
        except subprocess.TimeoutExpired as e:
            code=-1;text=(e.stdout.decode('utf-8','replace')if isinstance(e.stdout,bytes)else(e.stdout or ''))+'\nTIMEOUT\n'
        log=out/(name+'.log');log.write_text(text)
        row=dict(name=name,exitCode=code,passed=code==0,seconds=round(time.monotonic()-started,3),log=log.name,logSha256=sha(log))
        summaries=[]
        for line in text.splitlines():
            if line.startswith('RESULT '):summaries.append(json.loads(line[7:]))
        if summaries:row['summaries']=summaries
        if code:row['failure']=text[-6000:]
        results.append(row);print(name,'PASS'if code==0 else'FAIL',row['seconds'],flush=True)
        if code:print(text[-1800:],flush=True)
        return row
    build_ok=True
    if not a.skip_build:
        build_ok=launch('build-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],120)['passed']
        if build_ok:build_ok=launch('build-native',['g++','-std=c++17','-O1','-g1','-rdynamic','-pthread',
            '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
            *['-I'+str(ROOT/'native-engine'/s)for s in('','ui','web')],ROOT/'tests/native_eud_maps95.cpp',
            ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],900)['passed']
    binary=sha(exe)if exe.exists()else None
    rows=[]
    if build_ok:
        for item in maps:
            mode='payload'if item['id'] in('G4Dqc2dr','xk9hpy5k')else'smoke'
            runs=[launch(item['id']+'-'+mode,[exe,a.data.resolve(),item['path'],mode,a.frames],a.timeout)]
            if item['id']in('r3h3hgy5','dDzjhH8B','97RxyDYs'):
                runs.append(launch(item['id']+'-controls',[exe,a.data.resolve(),item['path'],'controls'],a.timeout))
            if item['id']=='dDzjhH8B':runs.append(launch(item['id']+'-camera',[exe,a.data.resolve(),item['path'],'larva-camera'],a.timeout))
            if item['id']=='r3h3hgy5':
                runs.append(launch(item['id']+'-camera',[exe,a.data.resolve(),item['path'],'ww2-camera'],a.timeout))
                runs.append(launch(item['id']+'-viewpoints',[exe,a.data.resolve(),item['path'],'viewpoints'],a.timeout))
            failures=[classify_failure(item['id'],r.get('failure',''))for r in runs if not r['passed']]
            if not failures:classification,reason='runnable_smoke_pass','All requested smoke, authored-control and replay/save checks passed; not a complete playthrough.'
            elif any(x[0]=='engine_gap'for x in failures):classification,reason='engine_gap','One or more runs failed without a verified capability diagnostic.'
            elif any(x[0]=='unresolved_eud_runtime_gap'for x in failures):classification,reason='unresolved_eud_runtime_gap','EUD runtime failure remains unresolved and is not converted into an expected rejection.'
            else:classification,reason='unsupported_eud_capability','Each failure matches an independently inspected unsupported authored capability.'
            rows.append(dict(id=item['id'],filename=item['filename'],archiveSha256=item['sha256'],sourceUrl=item['sourceUrl'],
                runnable=all(r['passed']for r in runs),classification=classification,classificationReason=reason,
                failures=[dict(classification=c,reason=r,diagnostic=d)for c,r,d in failures],fullPlaythrough=False,runs=runs))
    stable=sources==source_snapshot()and(binary==sha(exe)if exe.exists()else binary is None)
    unchanged=all(sha(path)==value for path,value in inputs.items())
    report=dict(build=95,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        passed=build_ok and stable and unchanged and len(rows)==len(maps) and all(x['runnable']for x in rows),
        complete=build_ok and len(rows)==len(maps),mapCount=len(maps),runnableMaps=sum(x['runnable']for x in rows),
        failedMaps=sum(not x['runnable']for x in rows),classificationCounts=dict(sorted(collections.Counter(x['classification']for x in rows).items())),requestedFrames=a.frames,sourceSha256=sources,
        sourcesUnchangedDuringRun=stable,inputSha256=inputs,originalInputsUnchangedDuringRun=unchanged,
        binarySha256=binary,buildSkipped=a.skip_build,commands=commands,results=results,maps=rows,
        limits=['Original archives are unchanged; no payload is removed or rewritten to obtain a passing map.',
            'The smoke run retains all authored human slots with idle peers; it is not a winning playthrough.',
            'Compiled maps must create live gameplay units, execute payload beyond startup, and perform virtual reads before counting as runnable.',
            'Reads, writes, payload execution, save continuation and replay parity are reported explicitly.',
            'No physical Android or two-phone test is implied.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps({k:report[k]for k in('passed','complete','mapCount','runnableMaps','failedMaps','sourcesUnchangedDuringRun')}))
    return 0 if report['passed']else 1

if __name__=='__main__':raise SystemExit(main())
