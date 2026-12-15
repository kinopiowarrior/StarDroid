"""Verify the disputed HP on the exact explosion frame, isolating a mine and its target.
Only the two selected units are imported into the PC test. The full native replay
is reported separately, including shots already in flight.
"""
import sys, json, struct
from pc_orders import *

def measure(header, stream):
    n,kind,frames,frame,slot,target=map(int,header.split()[1:])
    assert (n,kind,frames)==(2,55,1)
    spatial=[]
    for _ in range(2):
        key,*data=next(stream).split()
        assert key=='X' and len(data)==8
        spatial.append(list(zip(map(int,data[::2]),map(int,data[1::2]))))
    key,*occupied=next(stream).split();assert key=='T'
    raw=[];layers=[]
    for _ in range(n):
        layer=[];row=next(stream)
        while row.startswith('+ '):
            layer.append(tuple(map(int,row.split()[1:])))
            row=next(stream)
        layers.append(layer)
        initial,gs=seed(row);raw.append(initial)
    key,incoming=next(stream).split();assert key=='B'
    current=[next(stream).split() for _ in range(n)]
    live=[next(stream).split() for _ in range(n)]
    idx=next(i for i,v in enumerate(raw) if v[25]&65535==13)
    assert raw[idx][23]==raw[1-idx][1]
    restore(raw,*gs,50,layers,large=True)
    geo.install(uc,write,w)
    mapping={v[1]:i for i,v in enumerate(raw,1)}
    for axis,base in enumerate((0x66ff78,0x6769b8)):
        counts=collections.Counter()
        for j,(pointer,value) in enumerate(spatial[axis]):
            i=mapping[pointer];side=counts[i];counts[i]+=1
            write(base+8*j,i);write(base+8*j+4,value)
            write(unit(i)+0x13c+axis*8+4*side,j)
    for tile in occupied:
        addr=0xc00000+int(tile)*4
        write(addr,read(addr)|0x8000000)
    for i,v in enumerate(raw,1):
        # Ignore external references that cannot be resolved in the local scene.
        for off in (5,23,50):
            if v[off] and v[off] not in mapping:write(unit(i)+off*4,0)
        owner=v[19]&255;opponent=raw[2-i][19]&255
        byte(0x57eee8+36*owner,2);byte(0x58d634+12*owner+opponent,0)
        write(0x57f1ec+4*owner,1<<owner)
    write(0x57f23c,frame+1)
    advance(0x4ed000);advance(0x48c3d0)
    def record(b):
        return dict(hp256=struct.unpack_from('<i',b,8)[0],x=struct.unpack_from('<H',b,40)[0],
                    y=struct.unpack_from('<H',b,42)[0],order=b[77],phase=b[78])
    native=record(struct.pack('<84I',*struct.unpack('>84I',bytes.fromhex(current[idx][-1]))))
    pc=record(uc.mem_read(unit(idx+1),336))
    match=record(struct.pack('<84I',*struct.unpack('>84I',bytes.fromhex(live[idx][-1]))))
    return dict(frame=frame+1,slot=slot,target=target,nativeIsolated=native,pcIsolated=pc,
                nativeReplay=match,projectilesAimedAtMine=int(incoming),
                before=record(struct.pack('<84I',*raw[idx])),same=native==pc)
results=[measure(line,sys.stdin) for line in sys.stdin if line.startswith('! ')]
print(json.dumps(results,indent=2))
assert results and all(r['same'] for r in results)
