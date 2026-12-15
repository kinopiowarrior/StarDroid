"""Compare the six extra frame traces written via SD_EXTRA_TRACE by both replay drivers."""
import sys, struct, json, hashlib
from pathlib import Path
folder=Path(sys.argv[1])
source=Path(__file__).resolve().parents[2]/'validation'
manifest=json.loads((source/'games245.json').read_text())
fields=['Gas (8 players)','Slot, owner and type','Raw health, shields and energy',
        'Order, phase, timers and target','Fixed position, velocity, speed and directions',
        'Movement, status, waypoints and collision']
results=[]
for game in manifest['replays']:
    key=game['id']
    files=[folder/(key+'.'+s+'.deep') for s in ['native','java']]
    if not all(f.exists() and f.stat().st_size==(game['frames']+1)*48 for f in files):continue
    tracks=[f.read_bytes() for f in files]
    counts=[0]*6;first=[None]*6;overall=0;initial=[];intervals=[];ranges=[[] for _ in fields]
    for frame,(a,b) in enumerate(zip(*[struct.iter_unpack('>6Q',t) for t in tracks],strict=True)):
        if frame==0:
            initial=[i for i,(v,w) in enumerate(zip(a,b)) if v!=w]
            continue
        if a==b:continue
        overall+=1
        if not intervals or intervals[-1][1]+1!=frame:intervals.append([frame,frame])
        else:intervals[-1][1]=frame
        for i,(v,w) in enumerate(zip(a,b)):
            if v!=w:
                spans=ranges[i]
                if not spans or spans[-1][1]+1!=frame:spans.append([frame,frame])
                else:spans[-1][1]=frame
                counts[i]+=1
                if first[i] is None:first[i]=frame
    print(key,game['frames'],overall,first,counts,flush=True)
    results.append(dict(id=key,frames=game['frames'],split=overall,first=first,counts=counts,initial=initial,intervals=intervals,ranges=ranges,
                        native=hashlib.sha256(tracks[0]).hexdigest(),desktop=hashlib.sha256(tracks[1]).hexdigest()))
if len(sys.argv)>2:
    if len(results)!=len(manifest['replays']):raise RuntimeError("Missing full-length traces")
    counts=[sum(g['counts'][i] for g in results) for i in range(6)]
    total=sum(g['frames'] for g in results)
    diffs=sum(g['split'] for g in results)
    print(total,diffs,counts)
    out=dict(build=246,reference=manifest['desktop'],fields=fields,projection='FNV-1a style 64-bit groups, one step per unsigned 32-bit field, ordered visible units',
             frames=total,split=diffs,splitPerGroup=counts,replays=results)
    Path(sys.argv[2]).write_text(json.dumps(out,indent=2)+'\n')
