"""Validate the four independent PC sample groups against the native replay."""
import hashlib,struct
from pathlib import Path

def compare(raw, expected):
    def digest(id,b):
        return hashlib.sha256(b'SCREC-STATE'+struct.pack('<HHI',0,1,id)+b).hexdigest()
    with Path(raw).open('rb') as f:
        stats={k:dict(tested=0,split=0,first=None) for k in [1,3,5,7]}
        good=total=0
        first=None
        last=-1
        setup={}
        def take(n):
            b=f.read(n)
            if len(b)!=n:raise ValueError(f'Short sample payload near {last}')
            return b
        def group():
            n=take(4)
            count=int.from_bytes(n,'little')
            if count>3400:raise ValueError('Invalid list')
            return n+take(count*2)
        for line in Path(expected).read_text().splitlines():
            frame,*rest=line.split()
            frame=int(frame)
            assert frame>last and int.from_bytes(take(4),'little')==frame
            last=frame
            payload={1:take(4+8*53),3:take(12),5:take(1024),7:group()+group()}
            ok=True
            for field in rest:
                kind,b=field.split('=')
                k=int(kind)
                if frame==0:
                    setup[k]=digest(k,payload[k])==b
                    continue
                r=stats[k]
                r['tested']+=1
                if digest(k,payload[k])!=b:
                    if not r['split']:r['first']=frame
                    ok=False;r['split']+=1
            if frame==0:continue
            total+=1
            if ok:good+=1
            elif first is None:first=frame
        assert not f.read(1)
        return dict(samples=total,matched=good,first=first,last=last,groups=stats,setup=setup)
