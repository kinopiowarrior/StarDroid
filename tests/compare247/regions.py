"""Exercise the PC 1.16.1 pathing grid builder using terrain and tile flags only."""
import os,sys,struct,json,hashlib
from pathlib import Path
sys.path[:0]=[str(Path(__file__).resolve().parents[1]/('compare'+str(i))) for i in (236,245)]
from base import *
from terrain import Terrain,PATHS,EDGES,TILES
from unicorn import UC_HOOK_MEM_INVALID
geo=Terrain(os.environ['SD_TERRAIN'])
uc.mem_map(0xa00000,0x2e00000)
def w(p,v,n):uc.mem_write(p,v.to_bytes(n,'little'))
geo.install(uc,write,w)
w(0x5998e0,len(geo.walk)//32,2)
uc.mem_write(PATHS,bytes(len(geo.paths)))
uc.mem_write(EDGES,bytes(len(geo.edges)))
write(0x6d5bfc,0)
heap=0x1500000
def alloc(uc,pc,size,arg):
    global heap
    sp=uc.reg_read(UC_X86_REG_ESP)
    if pc==0x41006a:
        n=read(sp+4)
        assert 0<n<=0x300000,(hex(read(sp)),n,hex(sp))
        uc.reg_write(UC_X86_REG_EAX,heap)
        heap+=(n+63)&~63
        assert heap<0x3800000
    else:uc.reg_write(UC_X86_REG_EAX,1)
    uc.reg_write(UC_X86_REG_ESP,sp+20)
    uc.reg_write(UC_X86_REG_EIP,read(sp))
for site in (0x41006a,0x410070):uc.hook_add(UC_HOOK_CODE,alloc,begin=site,end=site)
def fault(uc,kind,addr,sz,v,data):
    print("Fault",hex(uc.reg_read(UC_X86_REG_EIP)),hex(addr),kind,hex(read(uc.reg_read(UC_X86_REG_ESP))),file=sys.stderr);return False
uc.hook_add(UC_HOOK_MEM_INVALID,fault)
write(stack,stop);write(stack+4,TILES);uc.reg_write(UC_X86_REG_ESP,stack)
uc.emu_start(0x484290,stop,count=450000000)
assert uc.reg_read(UC_X86_REG_EIP)==stop and uc.reg_read(UC_X86_REG_EAX)==1,hex(uc.reg_read(UC_X86_REG_EIP))
base=read(0x6d5bfc)
pc=bytes(uc.mem_read(base,len(geo.paths)))
def words(v):return struct.unpack_from('<65536H',v,12)
def compare(x,y,limit):
    return sum(a!=b for a,b in zip(x[:limit],y[:limit],strict=True))
def summary(v):
    ids=words(v)
    grid=[ids[256*y+x] for y in range(geo.h) for x in range(geo.w)]
    splits=max(0,max(grid)-8191)
    masks=[struct.unpack_from('<HHH',v,0x2000c+6*i) for i in range(splits)]
    n=struct.unpack_from('<I',v)[0]
    assert n<=5000 and splits<=25000
    components=[struct.unpack_from('<H',v,0x449fe+64*i)[0] for i in range(n)]
    return n,grid,masks,components
n,a,m,c=summary(pc)
h,b,t,d=summary(geo.paths)
report=dict(width=geo.w,height=geo.h,pcRegions=n,hostRegions=h,pcSplits=len(m),hostSplits=len(t),
        cells=len(a),differentTiles=compare(a,b,len(a)),differentSplits=compare(m,t,min(len(m),len(t)))+abs(len(m)-len(t)),
        differentComponents=compare(c,d,min(n,h))+abs(n-h),
        terrainSha256=hashlib.sha256(geo.tiles+geo.megas+geo.walk).hexdigest())
# Exercise the original route admission code using the PC-built graph.
# Populate the offline player's threat table with empty entries. The
# simulation host under test supplies no routes or AI target information.
write(0x69a604,0x1000000)
uc.mem_write(0x1000000,bytes(52*n))
write(0x58d6f8,100)
def accepted(src,dst):
    rw(UC_X86_REG_ESI,src)
    return run(0x437e70,0,(),dst)
def adjacent(v,root,i):
    off=0x449fc+64*i
    wt,sz=struct.unpack_from('<BB',v,off+6)
    ptr=struct.unpack_from('<I',v,off+12)[0]-root
    # Larger lists may be heap-allocated by the original routine.
    raw=uc.mem_read(root+ptr,sz*2) if v is pc else v[ptr:ptr+sz*2]
    a=struct.unpack('<%dH'%sz,raw)
    assert wt<=sz
    return a[:wt],a[wt:]
def classify(v,root):
    return [adjacent(v,root,i) for i in range(n)]
assert n==h and n<2500
pa=classify(pc,base)
def check():
    old=new=total=0;examples=[]
    lines=Path(os.environ['SD_TERRAIN']+'.routes').read_text().splitlines()
    rows={}
    for x in lines:
        i,k,v,u=map(int,x.split())
        assert 0<i<n and 0<k<n and v in (0,1) and u in (0,1)
        rows[i,k]=v,u
    covered=set()
    for i in range(1,n):
        for k in (i,*pa[i][0],*pa[i][1]):
            if not k:continue
            assert k<n
            if (i,k) in covered:continue
            covered.add((i,k))
            if (i,k) not in rows:continue
            previous,current=rows[i,k]
            actual=accepted(i,k)
            old+=int(actual!=previous)
            new+=int(actual!=current)
            total+=1
            if actual!=previous and len(examples)<6:examples.append([i,k,actual])
    return dict(testCount=total,priorDifferences=old,differences=new,examples=examples,
                missingLinks=len(covered-rows.keys()),extraLinks=len(rows.keys()-covered))
report['links']=check()
print(json.dumps(report))
if args.output:args.output.write_bytes(pc)
