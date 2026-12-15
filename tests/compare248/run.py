"""Repeat any PC test group and verify both saved trace hashes independently."""
import argparse, collections, concurrent.futures, hashlib, json, os, subprocess, sys, tempfile
from pathlib import Path
here=Path(__file__).resolve().parent
root=here.parents[1]
parser=argparse.ArgumentParser(description=__doc__)
for opt in ('core','probe','pc-exe','dat-root'):
    parser.add_argument('--'+opt,type=Path,required=True)
parser.add_argument('--replays',type=Path)
parser.add_argument('--geometry',type=Path)
parser.add_argument('--jobs',type=int,default=1)
parser.add_argument('--suite',action='append')
parser.add_argument('--limit',type=int,help='Maximum rows per suite')
parser.add_argument('--output',type=Path)
args=parser.parse_args()
def digest(f):return hashlib.sha256(f.read_bytes()).hexdigest()
frames=json.loads((root/'validation/frames248.json').read_bytes())
visual=json.loads((root/'validation/layers248.json').read_bytes())
if digest(args.pc_exe)!=frames['exe']:raise SystemExit('Expected a matching PC executable')
groups=collections.defaultdict(list)
counts=collections.Counter()
for item in frames['cases']+visual['cases']:
    suite=item.get('suite',item.get('batch'))
    if args.suite and suite not in args.suite:continue
    if args.limit and counts[suite]>=args.limit:continue
    game=item.get('game','weave')
    groups[suite,game,counts[suite]//6].append(item)
    counts[suite]+=1
if not counts or set(args.suite or [])-counts.keys():raise SystemExit('Unknown or empty suite')
def run(task):
    (suite,game,_),items=task
    if game!='weave' and not args.replays:raise SystemExit('Provide --replays for '+game)
    source='weave' if game=='weave' else args.replays/(game+'.rep')
    profile='batch' in items[0]
    env={k:v for k,v in os.environ.items() if k not in ('SD_POSES','SD_LAYERS','SD_GEOMETRY','SD_PROFILE')}
    if profile:
        if not args.geometry:raise SystemExit('The extended suites require --geometry')
        env.update(SD_POSES='1',SD_LAYERS='1',SD_GEOMETRY=str(args.geometry.resolve()))
    with tempfile.TemporaryDirectory() as scratch:
        path=Path(scratch)
        env.update(SD_TERRAIN=str(path/'geo'),STARDROID_CHECK236=str(args.dat_root.resolve()),SD_PROFILE=suite)
        lines=''.join(r['case'].split(' ',1)[1]+'\n' for r in items)
        with (path/'trace').open('wb') as out:
            subprocess.run([args.probe.resolve(),args.core.resolve(),source,path/'geo'],env=env,
                           input=lines.encode(),stdout=out,check=True)
        with (path/'trace').open('rb') as src:
            res=subprocess.run([sys.executable,here/'pc.py',args.pc_exe.resolve()],env=env,stdin=src,
                               stdout=subprocess.PIPE,check=True)
        rows=list(map(json.loads,res.stdout.splitlines()))
        for item,row in zip(items,rows,strict=True):
            for key in ('case','frames','native','pc'):
                if item[key]!=row[key]:raise RuntimeError((suite,item['case'],key,item[key],row[key]))
            if profile and row['layers']!=item['layers']:raise RuntimeError(('Layers changed',item['case']))
        return rows
with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
    results=[r for batch in pool.map(run,groups.items()) for r in batch]
if args.output:args.output.write_text(json.dumps(results)+'\n')
print('Reproduced',dict(counts),'including documented differences')
