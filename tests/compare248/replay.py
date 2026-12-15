"""Verify the native frame stream against both saved desktop digests."""
from pathlib import Path
import argparse, hashlib, json, os, subprocess, tempfile
root=Path(__file__).resolve().parents[2]
records=json.loads((root/'validation/parity248.json').read_bytes())['replays']
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("core",type=Path)
p.add_argument("match",type=Path)
p.add_argument("replay",type=Path,nargs='+')
p.add_argument('--extended',action='store_true',help='Only compare separate continuation traces')
args=p.parse_args()
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def test(path):
    ident=digest(path)
    row=next((r for r in records if r['sha']==ident),None)
    if row is None:raise SystemExit(f'No trace for {path.name}')
    if args.extended:
        if 'continued' not in row:return
        cont=row['continued']
        hashes=[cont['traces'][key][1]for key in ('main','detail')]
        frames=cont['frames']
        differences=cont['split']
    else:
        hashes=row['hashes']
        frames=row['frames']
        differences=row['split']
    with tempfile.TemporaryDirectory()as work:
        out=Path(work)/'run'
        env={k:v for k,v in os.environ.items() if k not in ('SD_SAMPLE_TIMES','SD_DUMP_TERRAIN','SD_UNIT_TIMELINE')}
        env['SD_EXTRA_TRACE']=str(out)+'.deep'
        subprocess.run([args.match.resolve(),args.core.resolve(),path.resolve(),out,str(frames)],env=env,check=True)
        if hashes!=[digest(out.with_suffix(ext))for ext in ('.cross','.deep')]:raise RuntimeError(row['id'])
        print('Verified',row['id'],frames,'frames,',differences,'recorded differences')
for path in args.replay:test(path)
