#!/usr/bin/env python3
"""Fresh retained memory/input/VM/CUnit/pool regressions on frozen test103 sources.

Historical suites retain their labels. The101 memory adaptation replaces the
old raw-weapon write rejection with storage/consumption checks and retains an
independent invalid-reference atomicity test. This wrapper records the
actual build103 inputs, binary/log identities, and final source stability.
"""
from pathlib import Path
import argparse, datetime, hashlib, json, os, re, subprocess, sys

ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def snapshot(kinds,with_input):
    files=[p for folder in ('native','native-engine','vendor') for p in (ROOT/folder).rglob('*')
           if p.is_file() and p.suffix in ('.h','.hpp','.cpp','.c')]
    files += [Path(__file__)]
    for kind in kinds:
        files += [ROOT/'tests'/f'run_eud_{kind}95.py',ROOT/'tests'/f'native_eud_{kind}95.cpp']
    if 'memory' in kinds:files += [ROOT/'tests/run_eud_memory101.py',ROOT/'tests/native_eud_memory101.cpp']
    if with_input:files.append(ROOT/'tests/native_eud_input95.cpp')
    if 'vm' in kinds:
        files += [ROOT/'tests'/name for name in ('create_eud_vm95.py','create_ums_fixtures89.py','EudAdmission95Test.java')]
        files.append(ROOT/'app/src/main/java/org/openbw/androidtest/NativeMapInfo.java')
    tracked=set();pending=list(files)
    while pending:
        path=pending.pop().resolve()
        if path in tracked:continue
        tracked.add(path)
        if path.suffix not in ('.cpp','.h','.hpp','.c'):continue
        for include in re.findall(r'^\s*#\s*include\s*"([^"]+)"',path.read_text(errors='replace'),re.M):
            for directory in (path.parent,ROOT/'native-engine',ROOT/'native-engine/ui',ROOT/'native-engine/web'):
                target=(directory/include).resolve()
                if target.is_file():pending.append(target);break
    return {p.relative_to(ROOT).as_posix():sha(p) for p in sorted(tracked)}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--group',choices=('all','memory-input','vm','vm-unit-pools'),default='all')
    p.add_argument('--data',required=True,type=Path)
    p.add_argument('--java-home',required=True,type=Path)
    p.add_argument('--output',type=Path)
    a=p.parse_args()
    kinds=['memory','vm','unit','pools'] if a.group=='all' else ['memory'] if a.group=='memory-input' else ['vm'] if a.group=='vm' else ['vm','unit','pools']
    with_input=a.group in ('all','memory-input')
    out=(a.output or ROOT/('build-native/retained-eud103-'+a.group)).resolve();out.mkdir(parents=True,exist_ok=True)
    before=snapshot(kinds,with_input);results=[];complete=False
    def run(name,command,receipt=None):
        command=list(map(str,command));log=out/(name+'.log')
        with log.open('w') as stream:
            result=subprocess.run(command,cwd=ROOT,stdout=stream,stderr=subprocess.STDOUT)
        row=dict(name=name,exitCode=result.returncode,command=command,log=str(log),logSha256=sha(log),passed=result.returncode==0)
        if receipt:
            report=json.loads((ROOT/receipt).read_text())
            report['testedBuild']=103
            report['retainedSuiteBuild']=report.get('retainedSuiteBuild',report.get('build'))
            (ROOT/receipt).write_text(json.dumps(report,indent=2)+'\n')
            row.update(receipt=receipt,receiptSha256=sha(ROOT/receipt),retainedSuiteBuild=report.get('retainedSuiteBuild',report.get('build')),passed=report.get('passed') is True and result.returncode==0)
        results.append(row);print(('PASS 'if row['passed']else'FAIL ')+name,flush=True)
        if not row['passed']:raise RuntimeError(log.read_text()[-8000:])
    try:
        for kind in kinds:
            receipt='validation/eud-'+kind+'103.json'
            runner=ROOT/('tests/run_eud_memory101.py' if kind=='memory' else f'tests/run_eud_{kind}95.py')
            command=[sys.executable,runner,'--output',out/kind,'--report',ROOT/receipt]
            if kind=='memory':command+=['--sanitizers']
            else:command+=['--data',a.data.resolve()]
            if kind=='vm':command+=['--java-home',a.java_home.resolve()]
            run(kind,command,receipt)
        if with_input:
            binary=out/'native-input'
            run('input-build',[os.environ.get('CXX','g++'),'-std=c++17','-O1','-I'+str(ROOT/'native-engine'),ROOT/'tests/native_eud_input95.cpp','-o',binary])
            run('input',[binary])
            report=dict(build=103,testedBuild=103,retainedSuiteBuild=95,passed=True,binarySha256=sha(binary),sourceSha256=before,
                        output=(out/'input.log').read_text(),scope='Native input action decoder; historical Android input UI suite not claimed.')
            (ROOT/'validation/eud-input103.json').write_text(json.dumps(report,indent=2)+'\n')
        complete=True
    finally:
        stable=snapshot(kinds,with_input)==before
        report=dict(testedBuild=103,passed=complete and stable and all(row['passed']for row in results),complete=complete,
                    sourceSha256=before,sourcesUnchangedDuringRun=stable,results=results,
                    createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat())
        (ROOT/('validation/root-retained103-'+a.group+'.json')).write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed']else 1


# Candidate103 retains prior assertions and records all transitive native inputs.
from retained_sources102 import augment_sources102
_historical_snapshot102=snapshot
def snapshot(*args,**kwargs):
    return augment_sources102(ROOT,_historical_snapshot102(*args,**kwargs),__file__)

if __name__=='__main__':raise SystemExit(main())
