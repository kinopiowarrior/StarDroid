"""Sustained PC comparisons. Only the opening unit records enter the PC state."""
import os,sys,hashlib,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"compare244"))
from pc import *
from trace244 import offsets, projected
from terrain import Terrain
import collections
uc.mem_map(0xa00000,0xa00000)
geo=Terrain(os.environ['SD_TERRAIN'])

def seed(row):
    op,num,seed,c1,c2,b=row.split()
    if op!='@' or num!='0':raise ValueError('Bad initial unit')
    return struct.unpack('>84I',bytes.fromhex(b)),(int(seed),int(c1),int(c2))

def play(header,rows):
    n,kind,frames,*info=map(int,header.split()[1:])
    layers=[];raw=[]
    indices=[]
    for _ in range(2):
        key,*values=next(rows).split()
        if key!="X" or len(values)!=4*n:raise ValueError("Invalid spatial seed")
        indices.append(list(zip(map(int,values[::2]),map(int,values[1::2]))))
    key,*occupied=next(rows).split()
    if key!="T": raise ValueError("Invalid building mask")
    for j in range(n):
        row=next(rows);layer=[]
        while row.startswith('+'):
            layer.append(tuple(map(int,row.split()[1:])))
            row=next(rows)
        layers.append(layer)
        initial,global_state=seed(row)
        raw.append(initial)
    restore(raw,*global_state,50,layers,large=True)
    geo.install(uc,write,w)
    mapping={v[1]:i for i,v in enumerate(raw,1)}
    for axis,base in enumerate((0x66ff78,0x6769b8)):
        sides=collections.Counter()
        for j,(pointer,value) in enumerate(indices[axis]):
            i=mapping[pointer];side=sides[i];sides[i]+=1
            assert side<2
            write(base+8*j,i);write(base+8*j+4,value)
            write(unit(i)+0x13c+axis*8+4*side,j)
    for tile in occupied:
        addr=0xc00000+int(tile)*4
        write(addr,read(addr)|0x8000000)
    for v in raw:
        off=48*(v[25]&65535)+4*(v[19]&255)
        for base in (0x582324,0x584de4):
            if base==0x582324 or v[55]&1:write(base+off,read(base+off)+1)
    # Both human sides have the same technology access in these fixtures.
    for k in range(44):
        byte((0x58ce24+24 if k<24 else 0x58f038+20)+k,1)
        byte((0x58cf44+24 if k<24 else 0x58f128+20)+k,1)
    fields=[offsets(v[25]&65535) for v in raw]
    for v,spans in zip(raw,fields):
        spans.extend([(20,24),(92,96)])
        if v[25]&65535 in (7,41,64):spans.append((200,204))
    hosttags={0:0,**mapping}
    pctags={0:0,**{unit(i):i for i in mapping.values()}}
    mismatch={};cnt=collections.Counter()
    native=hashlib.sha256();retail=hashlib.sha256()
    pos=[[v[25]&65535,v[19]&255,v[10]&65535,v[10]>>16] for v in raw]
    divergent=0
    sync=0
    for tick in range(1,frames+1):
        write(0x57f23c,tick)
        try:
            advance(0x4ed000)
            advance(0x48c3d0)
        except Exception:
            print('PC stop',header.strip(),tick,hex(rr(UC_X86_REG_EIP)),list(trace),file=sys.stderr)
            raise
        pcgame=struct.pack('<III',read(0x51ca14),read(0x59cca4),read(0x6283e8))
        money=struct.pack('<II',read(0x57f0f0),read(0x57f120))
        pcdata=uc.mem_read(unit(1),336*n)
        different=False
        for j in range(n):
            op,f,rng,c1,c2,buf=next(rows).split()
            if op!='@' or int(f)!=tick:raise ValueError('Invalid incoming frame')
            hostgame=struct.pack('<III',int(rng),int(c1),int(c2))
            if not j:
                retail.update(pcgame);native.update(hostgame)
                if hostgame!=pcgame:sync+=1
            left=bytearray(struct.pack('<84I',*struct.unpack('>84I',bytes.fromhex(buf)))+hostgame)
            right=pcdata[j*336:(j+1)*336]+pcgame
            right[240:248]=money
            for off in ((20,92,200) if (raw[j][25]&65535) in (7,41,64) else (20,92)):
                for data,ids in ((left,hosttags),(right,pctags)):
                    ptr=struct.unpack_from("<I",data,off)[0]
                    struct.pack_into("<I",data,off,ids.get(ptr,0xffffffff))
            x=projected(left,fields[j]);y=projected(right,fields[j])
            native.update(x);retail.update(y)
            if x==y and (j or hostgame==pcgame):continue
            different=True
            if bool(x[0])!=bool(y[0]):
                mismatch.setdefault('present',[tick,j,int(x[0]),int(y[0])]);cnt['present']+=1
            if x[0] and y[0]:
                spans=fields[j]
            else:spans=[]
            for lo,hi in spans+([(336,348)] if not j else []):
                if left[lo:hi]==right[lo:hi]:continue
                for b in range(lo,hi):
                    if left[b]!=right[b]:
                        name=hex(b)
                        mismatch.setdefault(name,[tick,j,left[b],right[b]])
                        cnt[name]+=1
        if different:divergent+=1
    print(json.dumps(dict(case=header.strip()[2:],frames=frames,start=pos,different=divergent,sync=sync,
        native=native.hexdigest(),pc=retail.hexdigest(),first=mismatch,counts=cnt),separators=(',',':')),flush=True)
if __name__=='__main__':
    for line in sys.stdin:
        if line.startswith('! '):play(line,sys.stdin)
