#!/usr/bin/env python3
"""Run retained assertions freshly on test104 without rewriting historical receipts."""
from pathlib import Path
import argparse, hashlib, json, re, subprocess, sys
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--group',choices=('memory','damage','graphics','vision','redraw'),required=True)
    ap.add_argument('--data',type=Path,required=True)
    ap.add_argument('--map',type=Path)
    ap.add_argument('--output',type=Path)
    a=ap.parse_args()
    if not re.search(r'ENGINE\s*=\s*104\b',(ROOT/'native/replay.h').read_text()):
        raise RuntimeError('Retained104 tests require actual engine104 sources')
    out=(a.output or ROOT/('build-native/retained-'+a.group+'104')).resolve();out.mkdir(parents=True,exist_ok=True)
    suite=101 if a.group=='memory' else 103
    runner=ROOT/'tests'/f'run_eud_{a.group}{suite}.py'
    # The retained harnesses reference only their historical tests. New104
    # suites have independent receipts and can be finalized concurrently.
    paths=[p for directory in ('native','native-engine','vendor','tests') for p in (ROOT/directory).rglob('*')
           if p.is_file() and p.suffix in ('.h','.hpp','.cpp','.c','.cc','.inc','.py')
           and (directory!='tests' or '104' not in p.name)]
    paths.append(Path(__file__).resolve())
    before={str(p.relative_to(ROOT)):sha(p) for p in sorted(paths)}
    raw=out/'reported-suite.json'
    command=[sys.executable,str(runner)]
    if a.group=='graphics':
        if a.map is None:raise RuntimeError('--map is required for graphics')
        command+=['--data',str(a.data.resolve()),'--map',str(a.map.resolve()),'--out',str(out)]
        raw=out/'report.json'
    else:
        command+=['--output',str(out),'--report',str(raw)]
        if a.group in ('memory','damage'):command+=['--sanitizers']
        else:command+=['--data',str(a.data.resolve())]
    log=out/'retained-run.log'
    with log.open('w') as stream:result=subprocess.run(command,cwd=ROOT,stdout=stream,stderr=subprocess.STDOUT)
    if not raw.is_file():raise RuntimeError(log.read_text(errors='replace')[-6000:])
    report=json.loads(raw.read_text());stable=all(sha(ROOT/n)==h for n,h in before.items())
    report.update(build=104,testedBuild=104,retainedSuiteBuild=suite,
                  retainedSuiteReceiptSha256=sha(raw),retainedRunnerCommand=command,
                  retainedRunnerExitCode=result.returncode,retainedRunnerLogSha256=sha(log),
                  passed=report.get('passed') is True and result.returncode==0 and stable,
                  sourcesUnchangedDuringWrapper=stable)
    report['sourceSha256']=before
    report.setdefault('limits',[]).append('Fresh retained assertions on engine104; suite labels identify their origin, not a historical pass carried forward.')
    target=ROOT/'validation'/f'eud-retained-{a.group}104.json';target.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'group':a.group,'testedBuild':104,'passed':report['passed'],'receipt':str(target.relative_to(ROOT))}))
    if not report['passed']:print(log.read_text(errors='replace')[-6000:])
    return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
