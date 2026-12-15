"""Compile portable mission evidence from three independently logged runs."""
import csv,sys,json,hashlib
from pathlib import Path
from collections import defaultdict
here=Path(__file__).resolve().parent
root=here.parents[1]
sys.path.insert(0,str(here.parent))
from audit_ai95 import NAMES
opening,long,trial,out=map(Path,sys.argv[1:5])
out.mkdir(parents=True,exist_ok=True)
def save(name,rows):
    with (out/name).open('w',encoding='utf-8',newline='') as f:
        w=csv.DictWriter(f,list(rows[0]),lineterminator='\n')
        w.writeheader()
        w.writerows(rows)
def parse(p):
    with p.open() as f:return list(csv.DictReader(f,delimiter='\t'))
def digest(p):
    return hashlib.sha256(p.read_bytes().replace(b'\r\n',b'\n')).hexdigest()
missions=json.loads((root/'missions.json').read_bytes())
inventory=[];detail=[];attacks=[];extended=[];opcodes=set();ids=set()
def summary(folder,mission,kind):
    code=mission['code']
    src=folder/str(code)
    log=src.with_suffix('.tsv')
    attack=src.with_suffix('.attacks')
    totals=src.with_suffix('.result')
    lines=totals.read_text().splitlines()
    m,frames,clock,outcome,threads,observed=map(int,lines[0].split())
    assert m==code and all(s.startswith('town ') for s in lines[1:])
    dispatch=parse(log)
    assert len(dispatch)==observed
    entries={r['script'] for r in dispatch}
    operations={int(r['op']) for r in dispatch}
    if kind=='opening':
        ids.update(entries);opcodes.update(operations)
        for r in dispatch:
            detail.append(dict(code=code,operation=NAMES[int(r['op'])],**r))
    grouped=defaultdict(list)
    for r in parse(attack):
        grouped[tuple(r[k] for k in ('script','owner','file','pc','town','requested','region','accepted','candidate','trial_advance'))].append(int(r['tick']))
    for (script,p,file,pc,town,need,region,accepted,candidate,skip),ticks in grouped.items():
        gaps=sorted(set(b-a for a,b in zip(ticks,ticks[1:])))
        attacks.append(dict(run=kind,code=code,script=script,owner=p,file=file,pc=pc,town=town,requested=need,
                            region=region,accepted=accepted,candidate=candidate,trial_advance=skip,
                            first=ticks[0],last=ticks[-1],visits=len(ticks),gaps=' '.join(map(str,gaps))))
    return dict(run=kind,code=code,title=mission['title'],frames=frames,ai_ticks=clock,outcome=outcome,
                script_ids=' '.join(sorted(entries)),opcode_types=len(operations),
                dispatches=sum(int(r['visits']) for r in dispatch),
                attack_do_checks=sum(len(v) for v in grouped.values()),
                attack_counter=sum(int(s.split()[5]) for s in lines[1:]),
                trace_sha256=digest(log),attack_sha256=digest(attack),summary_sha256=digest(totals))
for mission in missions:
    inventory.append(summary(opening,mission,'opening'))
    if mission['code'] in (110,208,306,401,508,509,510):
        extended.append(summary(long,mission,'baseline'))
        extended.append(summary(trial,mission,'trial'))
assert len(inventory)==64 and len(extended)==14
save('openers.csv',inventory)
save('instructions.csv',detail)
save('attack_checks.csv',attacks)
save('extended.csv',extended)
print('Frames',sum(r['frames'] for r in inventory),'script IDs',len(ids),'opcode types',len(opcodes))
print('Skipped attacks in diagnostic',[(r['code'],r['script'],r['visits']) for r in attacks if r['trial_advance']=='1'])
