#!/usr/bin/env python3
"""Verify genuine schema15/16/17/18 saves migrate to schema19 and continue deterministically."""
from pathlib import Path
import argparse, datetime, fcntl, hashlib, json, subprocess, time

ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def snapshot():
    paths=[p for directory in ('native','native-engine','vendor') for p in (ROOT/directory).rglob('*')
           if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl')]
    paths.extend([Path(__file__),ROOT/'tests/native_eud_migration109.cpp',ROOT/'tests/native_ums_integration89.cpp'])
    return {str(p.relative_to(ROOT)):sha(p) for p in sorted(paths)}
def provenance(directory,report_path,build):
    report=json.loads(report_path.read_text())
    if not report.get('passed') or report.get('testedBuild')!=build:
        raise ValueError('Genuine baseline exporter did not pass: '+str(report_path))
    expected=report.get('generatedInputSha256',report.get('artifactSha256',{}))
    inputs={str(report_path):sha(report_path)}
    for p in directory.iterdir():
        if not p.is_file():continue
        matches=[value for key,value in expected.items() if key.endswith('/'+p.name)]
        if len(matches)!=1 or sha(p)!=matches[0]:
            raise ValueError('Old fixture does not match genuine baseline export: '+str(p))
        inputs[str(p)]=sha(p)
    for line in (directory/'manifest.tsv').read_text().splitlines():
        cols=line.split('\t');p=Path(cols[1]);key='eud.scx' if int(cols[4]) else 'ordinary.scx'
        digest=report['artifactSha256'].get(key) if build==102 else report['inputSha256'].get(str(p))
        if not digest or sha(p)!=digest:raise ValueError('Baseline fixture map differs: '+str(p))
        inputs[str(p)]=digest
    return inputs
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',type=Path,required=True)
    p.add_argument('--schema15',type=Path,required=True);p.add_argument('--schema16',type=Path,required=True)
    p.add_argument('--schema17',type=Path,required=True)
    p.add_argument('--schema18',type=Path,required=True)
    p.add_argument('--schema18-latest',type=Path,required=True)
    p.add_argument('--provenance18-latest',type=Path,default=ROOT/'validation/eud-migration-export107.json')
    p.add_argument('--schema18-newest',type=Path,required=True)
    p.add_argument('--schema18-current',type=Path,required=True)
    p.add_argument('--provenance18-current',type=Path,default=ROOT/'validation/eud-migration-export109.json')
    p.add_argument('--provenance18-newest',type=Path,default=ROOT/'validation/eud-migration-export108.json')
    p.add_argument('--provenance18',type=Path,default=ROOT/'validation/eud-migration-export106.json')
    p.add_argument('--provenance17',type=Path,default=ROOT/'validation/eud-migration-export105.json')
    p.add_argument('--provenance15',type=Path,default=ROOT/'validation/eud-migration-export103.json')
    p.add_argument('--provenance16',type=Path,default=ROOT/'validation/eud-migration-export104.json')
    p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-migration109')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-migration109.json')
    p.add_argument('--compile-lock',type=Path,required=True,help='Shared flock path for serialized native compilation')
    p.add_argument('--skip-build',action='store_true');a=p.parse_args()
    for name in ('data','schema15','schema16','schema17','schema18','schema18_latest','schema18_newest','schema18_current','provenance18_current','provenance18_latest','provenance18_newest','provenance18','provenance15','provenance16','provenance17','output','report','compile_lock'):
        setattr(a,name,getattr(a,name).resolve())
    out=a.output;out.mkdir(parents=True,exist_ok=True);before=snapshot();steps=[]
    inputs={str(a.data/n):sha(a.data/n) for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
    inputs.update(provenance(a.schema15,a.provenance15,102));inputs.update(provenance(a.schema16,a.provenance16,103));inputs.update(provenance(a.schema17,a.provenance17,104));inputs.update(provenance(a.schema18,a.provenance18,105));inputs.update(provenance(a.schema18_latest,a.provenance18_latest,106));inputs.update(provenance(a.schema18_newest,a.provenance18_newest,107));inputs.update(provenance(a.schema18_current,a.provenance18_current,108))
    exe=out/'native-eud-migration109';receipt=out/'sources.json'
    def run(name,command,timeout=1200):
        command=list(map(str,command));started=time.monotonic();log=out/(name+'.log')
        try:
            result=subprocess.run(command,cwd=ROOT,text=True,encoding='utf-8',errors='replace',
                                  stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout)
            code,output=result.returncode,result.stdout
        except subprocess.TimeoutExpired as e:
            code=-1;output=(e.stdout.decode('utf-8','replace') if isinstance(e.stdout,bytes) else e.stdout or '')+'\nTIMEOUT\n'
        log.write_text(output);entry=dict(name=name,command=command,exitCode=code,logSha256=sha(log),seconds=round(time.monotonic()-started,3))
        for line in output.splitlines():
            if line.startswith('RESULT '):entry['summary']=json.loads(line[7:])
        steps.append(entry);print(name,'PASS' if code==0 else 'FAIL',flush=True)
        if code:print(output[-8000:],flush=True)
        return code==0
    okay=True
    if not a.skip_build:
        a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
        with a.compile_lock.open('a') as lock:
            print('Waiting for shared native compile lock',flush=True);fcntl.flock(lock,fcntl.LOCK_EX)
            okay=run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
            if okay:okay=run('compile',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI',
                '-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')],
                ROOT/'tests/native_eud_migration109.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
    binary=sha(exe) if exe.exists() else None
    if okay and a.skip_build:
        recorded=json.loads(receipt.read_text())
        if recorded.get('sourceSha256')!=before or recorded.get('binarySha256')!=binary:
            raise ValueError('Existing migration binary does not match current complete source receipt')
    elif okay and before==snapshot():
        receipt.write_text(json.dumps(dict(testedBuild=109,sourceSha256=before,binarySha256=binary),indent=2)+'\n')
    if okay:okay=run('migrate',[exe,a.data,a.schema15,a.schema16,a.schema17,a.schema18,a.schema18_latest,a.schema18_newest,a.schema18_current],300)
    stable=before==snapshot() and (not binary or binary==sha(exe))
    unchanged=all(sha(path)==digest for path,digest in inputs.items())
    report=dict(testedBuild=109,targetSchema=19,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        passed=okay and stable and unchanged,sourcesUnchangedDuringRun=stable,inputsUnchangedDuringRun=unchanged,
        sourceSha256=before,inputSha256=inputs,binarySha256=binary,buildSkipped=a.skip_build,steps=steps,
        scope='Twenty-one valid genuine102/schema15,103/schema16,104/schema17,105/schema18,106/schema18,107/schema18 and108/schema18 ordinary, Classic and Modern saves. All schema19 options/recovery fields default to zero after dirty state; current19 recovery metadata roundtrips. Current19 preserves a nonzero dormant free-unit shield construction rate, while all genuine older free slots default to zero after dirty state. Fresh repulse layout1 survives a coherent current19 save/restore, while every genuine older save restores layout0 and retains its legacy pointer allocation throughout continuation. Older defaults and nondefault105 pointer/disconnect/chat/queue backing bytes/unit word, pause quotas, damage/redraw and independent image capture are verified after deliberately different live state. Three actual120-frame continuations per fixture and schema19 re-encoding and continuation. Affected collapsed-string legacy rejection retains its explicitly historical107 focused text evidence; this gate admits only valid genuine saves.',
        limits=['Native host validation, not physical Android validation or original community-map playthroughs.',
                'Old fixtures are never generated by the candidate; exporter provenance and every fixture/map hash are checked.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
