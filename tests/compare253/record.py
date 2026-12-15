"""Collect only numeric results, short script IDs and simulation counters from a private test run."""
from pathlib import Path
import csv, gzip, hashlib, io, itertools, json, re, sys
from collections import defaultdict

here=Path(__file__).resolve().parent
root=here.parents[1]
missions=json.loads((root/'missions.json').read_bytes())
cases=[9,101,102,109,110,205,208,306,307,401,506,508,509,510,514,524]
phases=['before','normal','hard']
def sha(data):return hashlib.sha256(data).hexdigest()
def lines(text,sep=','):return list(csv.DictReader(io.StringIO(text),delimiter=sep))
def numeric(text):return [{k:int(v) for k,v in r.items()} for r in lines(text)]
def canonical(rows):return sorted(tuple(sorted(d.items())) for d in rows)
def raw_runs(path):
    assert len(list(path.glob('*.result')))==len(missions)==64
    return {str(m['code']):{ext:(path/f"{m['code']}.{ext}").read_text()
                           for ext in ['tsv','attacks','waves','result']} for m in missions}

def campaign(runs):
    by_mission=[]
    scripts=set()
    terminal=[]
    for m in missions:
        code=m['code']
        src=runs[str(code)]
        mission,frames,tick,outcome,threads,seen=map(int,src['result'].splitlines()[0].split())
        assert mission==code and 'error ' not in src['result']
        ops=lines(src['tsv'],'\t')
        assert len(ops)==seen
        scripts.update(r['script'] for r in ops)
        attempts=lines(src['attacks'],'\t')
        launches=[x for x in lines(src['waves'],'\t') if x['event']=='launch' and int(x['members'])>0]
        per_site=defaultdict(list)
        for r in attempts:
            assert int(r['trial_advance'])==0
            per_site[r['script'],int(r['owner']),int(r['file']),int(r['pc'])].append(int(r['tick']))
        spans=[]
        for (script,owner,file,pc),ticks in per_site.items():
            # Consecutive retries are exactly 31 ticks apart. A later visit can be another wave.
            for _,seq in itertools.groupby(enumerate(ticks),key=lambda i:i[1]-31*i[0]):
                times=[i[1] for i in seq]
                span=times[-1]-times[0]
                spans.append(span)
                if span>3000 and tick-times[-1]<31:
                    terminal.append(dict(mission=code,script=script,owner=owner,pc=pc,
                                         start=times[0],last=times[-1],ticks=span))
        by_mission.append(dict(code=code,title=m['title'],frames=frames,ticks=tick,outcome=outcome,
                               polls=len(attempts),longestPollSpan=max(spans,default=0),
                               spansOver3000=sum(i>3000 for i in spans),nonemptyLaunches=len(launches)))
    return dict(entries=len(by_mission),frames=sum(m['frames'] for m in by_mission),
                ended=sum(m['outcome']!=0 for m in by_mission),scripts=len(scripts),
                polls=sum(m['polls'] for m in by_mission),longestPollSpan=max(m['longestPollSpan'] for m in by_mission),
                missionsOver3000=sum(m['spansOver3000']>0 for m in by_mission),
                spansOver3000=sum(m['spansOver3000'] for m in by_mission),
                terminalLongPolls=terminal,missions=by_mission)

def summarize(data):
    metrics={phase:campaign(data[phase]) for phase in phases}
    assert {c['code'] for c in metrics['before']['missions'] if c['spansOver3000']}==set(cases)
    assert metrics['normal']['spansOver3000']==metrics['hard']['spansOver3000']==0
    stalled={(r['mission'],r['owner'],r['pc']) for r in metrics['before']['terminalLongPolls']}
    saves=numeric(data['saves'])
    assert len(saves)==19 and len(stalled)==11 and {r['mission'] for r in saves}==set(cases)
    assert stalled<={(r['mission'],r['owner'],r['pc']) for r in saves}
    assert all(0<r['steps']<=150 for r in saves)
    manager=numeric(data['manager'])
    routes=numeric(data['routes'])
    waits=numeric(data['waits'])
    assert len(manager)==33 and canonical(manager)==canonical(data['pcManager'])
    assert len(routes)==176 and {r['mission'] for r in routes}==set(cases)
    assert canonical(routes)==canonical(data['pcRoutes'])
    assert canonical(numeric(data['sweep']))==canonical(data['pcSweep'])
    assert len(waits)==40 and all(r['match']==1 and r['native_delay']==r['pc_delay'] for r in waits)
    assert data['skirmishPre']==data['skirmishPost']
    control=numeric(data['skirmishPre'])
    assert len(control)==1800 and len({(r['difficulty'],r['first'],r['second']) for r in control})==12
    assert 'PASS 39 Hard campaign checks' in data['hardChecks']
    assert 'PASS three launchers' in data['pending']
    omega=data['normal']['510']
    waves=lines(omega['waves'],'\t')
    calls=lines(omega['attacks'],'\t')
    launches=[]
    assert {r['owner'] for r in data['pcSweep']}=={0,1,6}
    for r in data['pcSweep']:
        p=r['owner']
        events=[e for e in waves if int(e['owner'])==p and e['event']=='launch']
        assert int(events[0]['members'])==0 and int(events[0]['tick'])==r['release']
        # The controlled seed can select another region in the same sweep window.
        assert any(t['seed']==0 and t['opcode']==14 and not t['wave'] and t['owner']==p and
                   (t['stage'],t['goal'])==(r['stage'],r['goal']) for t in manager)
        opening=[int(c['tick']) for c in calls if int(c['owner'])==p and int(c['requested'])==0]
        assert opening[0]==1808 and max(opening)==r['resume']
        first=next(e for e in events if int(e['members'])>0)
        launches.append({k:int(first[k]) for k in ['owner','tick','members','advancing','engaged']})
    return dict(build=253,frameCap=120000,pcVersion='1.16.1',routes=len(routes),dispatch=len(manager),
                waits=len(waits),omegaSweep=len(data['pcSweep']),omegaFirstGroups=launches,restoredScripts=saves,
                hardChecks=39,skirmishes=12,skirmishCheckpoints=len(control),
                skirmishSha256=sha(data['skirmishPre'].encode()),runs=metrics)

def record(work,dest):
    if not __debug__:raise RuntimeError('Run with Python assertions enabled')
    data={p:raw_runs(work/p) for p in phases}
    for name,file in [('manager','manager.csv'),('sweep','manager.csv.sweep'),('waits','paired.csv'),('routes','fronts/choices.csv'),
                      ('skirmishPre','control-pre.csv'),('skirmishPost','control-post.csv')]:
        data[name]=(work/file).read_text()
    for name,file in [('pcManager','pc-manager.json'),('pcSweep','pc-sweep.json')]:
        data[name]=json.loads((work/file).read_bytes())
    data['pcRoutes']=[r for n in cases for r in json.loads((work/f'fronts/{n}.json').read_bytes())]
    data['saves']='mission,tick,owner,pc,steps\n'+''.join(x+'\n' for x in (work/'load.log').read_text().splitlines()
                       if re.fullmatch(r'\d+,\d+,\d+,\d+,-?\d+',x))
    for key,file in [('hardChecks','hardcheck.log'),('pending','manager.log')]:
        data[key]=[x for x in (work/file).read_text().splitlines() if x.startswith('PASS ')]
    data['pending']='\n'.join(data['pending'])
    out=summarize(data)
    archive=gzip.compress(json.dumps(data,separators=(',',':')).encode(),mtime=0)
    dest.mkdir(exist_ok=True,parents=True)
    (dest/'observations253.json.gz').write_bytes(archive)
    out['observationsSha256']=sha(archive)
    (dest/'campaign253.json').write_text(json.dumps(out,indent=2)+'\n')
    for phase,metrics in out['runs'].items():
        print(phase,{k:v for k,v in metrics.items() if not isinstance(v,list)})
    print('Omega',out['omegaFirstGroups'])
if __name__=='__main__':record(Path(sys.argv[1]),Path(sys.argv[2]))
