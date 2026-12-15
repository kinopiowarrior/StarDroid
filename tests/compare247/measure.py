"""Compare two full-game simulation traces. Setup is tracked separately."""
import hashlib,gzip,struct
from pathlib import Path

def stream(path):
    f=Path(path)
    return f.read_bytes() if f.exists() else gzip.decompress(Path(str(f)+'.gz').read_bytes())

def measure(reference,host,frames):
    def channel(name):
        return (stream(str(k)+'.'+name) for k in (reference,host))
    primary=list(channel('cross'));secondary=list(channel('deep'))
    counts=[0]*9;initial=[];first=[None]*9
    bins=[[0]*3 for i in range(64)]
    split=main=deep=0
    groups=[0]*64
    assert all(len(t)==(frames+1)*48 for t in secondary)
    assert all(t.count(b'\n')==frames+1 for t in primary)
    if any(a!=b for a,b in (primary,secondary)):
        size=struct.Struct('>6Q')
        for i,(a,b) in enumerate(zip(*(t.splitlines() for t in primary),strict=True)):
            changes=[]
            if a!=b:
                x,y=a.split(),b.split()
                assert int(x[0])==int(y[0])==i and len(x)==len(y)==11
                if x[1]!=y[1]:changes.append(0)
                if x[2]!=y[2]:changes.append(1)
                if x[3:]!=y[3:]:changes.append(2)
            off=i*48
            if secondary[0][off:off+48]!=secondary[1][off:off+48]:
                x,y=(size.unpack_from(t,off) for t in secondary)
                changes.extend(k+3 for k,(u,v) in enumerate(zip(x,y)) if u!=v)
            if i==0:
                initial=changes
                continue
            if not changes:continue
            m=int(changes[0]<3);d=int(changes[-1]>=3)
            slot=(i-1)*64//frames
            split+=1;main+=m;deep+=d
            bins[slot][0]+=m;bins[slot][1]+=d;bins[slot][2]+=1
            for k in changes:
                counts[k]+=1
                if first[k] is None:first[k]=i
                groups[slot]|=1<<k
    traces={name:[hashlib.sha256(t).hexdigest() for t in pair] for name,pair in [('main',primary),('detail',secondary)]}
    return dict(frames=frames,split=split,main=main,detail=deep,first=first,counts=counts,initial=initial,traces=traces,
                bins=bins if split else [],groups=groups if split else [])
