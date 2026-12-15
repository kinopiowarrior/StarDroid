"""Check the archived evidence offline. Does not run the game or a simulator."""
import csv,sys,json,gzip,hashlib
from pathlib import Path
if not __debug__:raise SystemExit('Please enable Python assertions')
here=Path(__file__).resolve().parent
folder=Path(sys.argv[1]) if len(sys.argv)>1 else here/'evidence'
root=here.parents[1]
v=root/'validation'
sys.path.insert(0,str(here.parent/'compare251'))
import events

def read(p):return json.loads(p.read_bytes())
def table(name):
    with (folder/name).open(encoding='utf-8') as f:return list(csv.DictReader(f))

r=read(folder/'replays.json')
assert hashlib.sha256((here/'sc4j-last-target.patch').read_bytes().replace(b'\r\n',b'\n')).hexdigest()==r['patch']
stock={x['id']:x for x in read(v/'parity249.json')['replays']}
old=read(v/'replay-differences251.json')
cases=json.loads(gzip.decompress((v/'observations251.json.gz').read_bytes()))
assert cases['exe']==r['exe']
for row,case in zip(r['pcTests'],cases['events'],strict=True):
    for key in ('id','old','new','spell'):assert row[key]==case[key]
    case['pc']=row['pc']
events.verify(cases['events'])
assert len(r['replays'])==len({q['id'] for q in r['replays']})==6
assert set(old)=={q['id'] for q in r['replays'][:2]}
assert len(r['channels'])==9
for q in r['replays']:
    i=q['id']
    assert all(q[k]==stock[i][k] for k in ('file','sha','map','frames','peerTerrainDelta'))
    expected=stock[i]['ref']
    assert q['tablesUsed']
    if i in old:
        assert expected==old[i]['simulator']
        expected=old[i]['observed']
        first=min(n for n in q['terrain']['first'] if n is not None)
        assert first==next(x['first'] for x in cases['events'] if x['id']==i)
        assert q['terrain']['split']>0 and q['raw']['split']>0
        for n,k in enumerate(('main','detail')):
            assert q['terrain']['traces'][k]==[old[i]['simulator'][n],expected[n]]
    result=q['fixed']
    assert result['initial']==[] and result['split']==0 and result['counts']==[0]*9
    assert result['first']==[None]*9
    for n,k in enumerate(('main','detail')):assert result['traces'][k]==[expected[n]]*2
assert sum(q['frames'] for q in r['replays'])==r['frames']==240272
print('Verified six replay records and six PC cast checks.')

missions=table('openers.csv')
meta=read(root/'missions.json')
assert len(missions)==len({x['code'] for x in missions})==len(meta)==64
ops=table('instructions.csv')
assert len({x['script'] for x in ops})==134 and len({x['op'] for x in ops})==55
checks=table('attack_checks.csv')
extended=table('extended.csv')
for x,y in zip(missions,meta,strict=True):
    assert (int(x['code']),x['title'])==(y['code'],y['title'])
    seen=[o for o in ops if o['code']==x['code']]
    assert sum(int(row['visits']) for row in seen)==int(x['dispatches'])
    assert sorted({row['script'] for row in seen})==x['script_ids'].split()
    assert len({row['op'] for row in seen})==int(x['opcode_types'])
    assert all(0<=int(row['first'])<=int(row['last'])<=int(x['ai_ticks']) for row in seen)
    assert sum(int(row['visits']) for row in seen if row['op']=='14')==int(x['attack_do_checks'])
    assert int(x['frames'])==18000 or int(x['outcome'])!=0
assert sum(int(x['frames']) for x in missions)==1058441
assert sum(bool(x['script_ids']) for x in missions)==55
assert len(extended)==14
for x in missions+extended:
    group=[row for row in checks if (x['run'],x['code'])==(row['run'],row['code'])]
    assert sum(int(row['visits']) for row in group)==int(x['attack_do_checks'])
for x in extended[::2]:
    y=next(z for z in extended if z['code']==x['code'] and z['run']=='trial')
    if x['code']=='510':
        assert (x['frames'],x['attack_counter'],y['frames'],y['attack_counter'])==('60000','0','19532','13')
    else:
        assert all(x[k]==y[k] for k in x if k!='run')
for run,count,last in [('opening',523,17990),('baseline',1878,59995)]:
    flagged=[row for row in checks if row['run']==run and row['requested']=='0'
             and row['region']=='-1' and row['accepted']=='0']
    assert len(flagged)==3 and {row['script'] for row in flagged}=={'ZB0A','ZB0C','ZB0E'}
    for row in flagged:
        assert (row['code'],row['gaps'],row['first'],int(row['last']),int(row['visits']))==('510','31','1808',last,count)
assert sum(int(row['visits']) for row in checks if row['trial_advance']=='1')==3
omega=read(folder/'omega.json')
assert omega['aiTick']==1808 and len(omega['owners'])==3
for player in omega['owners']:
    assert player['campaign'] and player['hostRegion']==-1 and player['hostNextTick']==1839
    assert player['pcNoEnemy']['advance'] and player['pcNoEnemy']['selectedRegion']==-1
    assert len(player['varySeed'])==4
    for t in [player['pc'],*player['varySeed'].values()]:
        assert not t['advance'] and t['state']==8 and 0<t['selectedRegion']<omega['regions']
    assert any(int(row['owner'])==player['owner'] and int(row['pc'])==player['offset'] for row in flagged)
pairs=table('paired.csv')
assert len(pairs)==40
assert all(int(x['match'])==(x['native_delay']==x['pc_delay']) for x in pairs)
assert {(int(x['opcode']),int(x['condition']),int(x['native_delay']),int(x['pc_delay']))
        for x in pairs if x['match']=='0'}=={(14,0,31,0),(18,2,30,31),(18,18,30,31),(53,16,30,31),(53,18,30,31)}
scripts=read(v/'stock-ai-audit112.json')['scripts']
assert len(scripts)==293 and all(not {17,18,52,53}.intersection(x['opcodes']) for x in scripts)
print('Verified 64 openers, 14 extended runs, 40 dispatch tests and the Omega snapshot results.')
