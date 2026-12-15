from pathlib import Path
import collections,itertools,sys,json,csv,gzip,statistics
source,work,dest=map(lambda p:Path(p).resolve(),sys.argv[1:])
dest.mkdir(exist_ok=True,parents=True)
pack=json.loads((source/'missions.json').read_bytes())
names={m['code']:m['title'] for m in pack}
styles=['Idle','Attack','Defend','Raid','Survival stress']
header='code title mode profile frames ticks outcome routes nonempty_departures longest_gather late_departures inputs gather_commands train_commands move_commands hold_commands targets_by_player targets_by_enemy saves final_hash attempts max_wait over3000'.split()
runs=[];choices=[];waits=[];phases=[];samples=[]
def write(file,cols,rows):
 with (dest/file).open('w',newline='') as out:
  w=csv.writer(out);w.writerow(cols);w.writerows(rows)
def getlines(p):
 for line in p.read_text().splitlines():
  yield list(map(int,line.split()))
for s in sorted(work.glob('*.summary')):
 c,p,h=map(int,s.stem.split('-'))
 row,=getlines(s)
 assert len(row)==16
 assert row[2] in (0,1,2)
 at=collections.defaultdict(list)
 for tick,tid,owner,file,pc in getlines(s.with_suffix('.attempts')):
  at[tid,owner,file,pc].append(tick)
 spans=[]
 for key,v in at.items():
  for k,g in itertools.groupby(enumerate(v),lambda e:e[1]-31*e[0]):
   steps=[q[1]for q in g];span=steps[-1]-steps[0];spans.append(span)
   waits.append([s.stem,*key,steps[0],steps[-1],len(steps),span])
 attempts=sum(map(len,at.values()))
 runs.append([c,names[c],['Normal','Hard'][h],styles[p],*row,attempts,max(spans,default=0),sum(x>3000 for x in spans)])
 if row[3]:
  with s.with_suffix('.pc.csv').open() as f:
   a=list(csv.reader(f));assert len(a)==row[3]+1
   choice_header=a[0]
   for r in a[1:]:
    assert r[0]==s.stem
    choices.append(r)
 for a in getlines(s.with_suffix('.events')):phases.append([s.stem,*a])
 for a in getlines(s.with_suffix('.checks')):samples.append([s.stem,*a])
write('runs.csv',header,runs)
write('routes.csv',choice_header,choices)
write('waits.csv','case script owner file instruction first_tick last_tick checks span'.split(),waits)
write('phases.csv','case tick owner phase stage goal started requested members campaign_flag'.split(),phases)
write('samples.csv','case frame tick host_hash'.split(),samples)
d=[dict(zip(header,a))for a in runs]
print(len(d),'runs',sum(r['frames']for r in d),'steps',len(choices),'choices',len({r[0].split('-')[0] for r in choices}),'codes',len(samples),'samples')
print('waits',len(waits),'checks',sum(r['attempts'] for r in d),'hi',max(r['max_wait']for r in d),'over',sum(r['over3000']for r in d),'gather',max(r['longest_gather']for r in d))
print('pc',sum(r[8]!=r[9] or r[10]!=r[11] or r[12]!=r[13] for r in choices),'diffs','no stage',sum(r[8]=='-1' for r in choices),'late',sum(int(r[2])>=120000 for r in choices))
for style in styles[1:]:
 g=[r for r in d if r['profile']==style]
 print(style,len(g),collections.Counter(r['outcome'] for r in g),'input',sum(bool(r['inputs'])for r in g),'target',sum(bool(r['targets_by_enemy'])for r in g),'routes',sum(r['routes']for r in g),'launches',sum(r['nonempty_departures']for r in g),'late',sum(r['late_departures']for r in g))
print('past120k',sum(r['ticks']>120000 for r in d),'180k',sum(r['frames']>=180000 for r in d),'max late game',max(r['ticks'] for r in d),'saves',sum(r['saves'] for r in d))
print('omega',[(r['profile'],r['mode'],r['routes'],r['nonempty_departures'],r['max_wait'])for r in d if r['code']==510])
print('different',sum(len(set(r['final_hash'] for r in d if r['code']==c and r['mode']==m and r['profile']!=styles[4]))>1 for c in names for m in ['Normal','Hard']))
