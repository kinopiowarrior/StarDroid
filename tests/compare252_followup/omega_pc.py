"""Evaluate a single AI instruction on a host snapshot, never a PC mission run."""
from pathlib import Path
import os,sys,json
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here.parent/'compare236'),str(here.parent/'compare245')]
if len(sys.argv)!=5 or not __debug__:
    raise SystemExit("omega_pc.py PC_EXE BIN_DIR SNAPSHOT_PREFIX OUT_JSON (assertions on)")
prefix,dest=map(Path,sys.argv[3:])
os.environ['STARDROID_CHECK236']=sys.argv[2]
del sys.argv[2:]
from base import uc,w,r,read,write,UC_X86_REG_ESP,UC_X86_REG_EIP
from terrain import Terrain,PATHS

uc.mem_map(0xa00000,0xc00000)
terrain=Terrain(str(prefix)+'.map')
terrain.install(uc,write,w)
th,code,stack,stop=0x1310000,0x1320000,0x13f0000,0x13f1000
rows=[line.split() for line in Path(str(prefix)+'.inputs').read_text().splitlines()]
units=[list(map(int,row[1:])) for row in rows if row[0]=='unit']
def install_units():
    active=0
    owned=[0]*12
    for i,(listed,p,original,t,order,x,y,flags,detected) in reversed(list(enumerate(units))):
        unit=0x1400000+336*i
        sprite=0x1500000+64*i
        w(unit+12,sprite);w(sprite+10,original,1);w(sprite+20,x+(y<<16))
        w(unit+0x4c,p,1);w(unit+0x4d,order,1);w(unit+0x64,t,2)
        w(unit+0xdc,flags);w(unit+0xe4,detected)
        w(unit+0x6c,owned[p]);owned[p]=unit
        if listed:w(unit+4,active);active=unit
    write(0x628430,active)
    for p,head in enumerate(owned):write(0x6283f8+4*p,head)
install_units()

def attempt(p,pc,x,y,campaign,*alliance,control=False,seed=None):
    assert len(alliance)==12
    regions=0x1200000
    count=r(PATHS,2)
    assert count<2500
    uc.mem_write(regions,bytes(0x34*2500))
    for i in range(count):
        w(regions+0x34*i,i,2);w(regions+0x34*i+4,p,1)
    for row in rows:
        if row[0]=='region' and int(row[1])==p:
            i,state,flags=map(int,row[2:])
            assert i<count
            w(regions+0x34*i+5,state,1)
            w(regions+0x34*i+8,flags,2)
    write(0x69a604+4*p,regions)
    uc.mem_write(0x58d634+12*p,bytes([1]*12 if control else alliance))
    player=0x690100+p*0x4e8
    uc.mem_write(player,bytes(0x4e8))
    write(player,0x20 if campaign else 0)
    uc.mem_write(th,bytes(52))
    write(0x68c100,th);write(0x68c104,code)
    write(th+8,4);write(th+16,p);write(th+36,x);write(th+40,y)
    uc.mem_write(code,bytes([9,0,0,0,14,2,120,0,36]))
    write(0x6d11c8,int(seed is not None));write(0x51ca14,seed or 0)
    write(0x58d6f8,113)
    write(stack,stop);uc.reg_write(UC_X86_REG_ESP,stack)
    uc.emu_start(0x45cbd0,stop,count=60_000_000)
    assert uc.reg_read(UC_X86_REG_EIP)==stop,hex(uc.reg_read(UC_X86_REG_EIP))
    slot=r(player+6,2)-1
    assert slot<count
    assert (read(th+8),read(th+12)) in [(4,30),(8,120)]
    return dict(advance=read(th+8)==8,selectedRegion=slot,state=r(regions+slot*0x34+5,1) if slot>=0 else None)

result={'aiTick':1808,'units':len(units),'regions':r(PATHS,2),'owners':[]}
for row in rows:
    if row[0]!='player':continue
    values=list(map(int,row[1:]))
    p,pc=values[:2]
    host=[v for v in rows if v[:3]==['retry',str(p),str(pc)]]
    assert len(host)==1
    record=dict(owner=p,offset=pc,campaign=bool(values[4]),hostNextTick=int(host[0][3]),
                hostRegion=int(host[0][4]),pc=attempt(*values),pcNoEnemy=attempt(*values,control=True))
    record['varySeed']={str(seed):attempt(*values,seed=seed) for seed in (0,1,123456789,0xdeadbeef)}
    result['owners'].append(record)
    print(p,record['pc'],[run['selectedRegion'] for run in record['varySeed'].values()])
assert len(result['owners'])==3
dest.write_text(json.dumps(result,indent=2)+'\n')
