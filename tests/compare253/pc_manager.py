"""Test the PC dispatch, one gathering-region visit and the next interpreter poll on a projected state."""
from pathlib import Path
import os,sys,json
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here.parent/'compare236'),str(here.parent/'compare245')]
routes=sys.argv[-1:] == ['--routes']
if routes:sys.argv.pop()
if len(sys.argv)!=5 or not __debug__:
    raise SystemExit("pc_manager.py PC_EXE BIN_DIR SNAPSHOT_PREFIX OUT_JSON (assertions on)")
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

def attempt(p,pc,x,y,campaign,*alliance,control=False,seed=None,elapsed=0,wave=0,op=14):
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
    uc.mem_write(code,bytes([9,0,0,0,op,2,120,0,36]))
    write(0x6d11c8,int(seed is not None));write(0x51ca14,seed or 0)
    write(0x58d6f8,113)
    w(player+24,wave,2)
    write(stack,stop);uc.reg_write(UC_X86_REG_ESP,stack)
    uc.emu_start(0x45cbd0,stop,count=60_000_000)
    assert uc.reg_read(UC_X86_REG_EIP)==stop,hex(uc.reg_read(UC_X86_REG_EIP))
    slot=r(player+6,2)-1
    assert slot<count
    assert (read(th+8),read(th+12)) in [(4,30),(8,120)]
    if routes:
        return dict(mission=int(prefix.name),owner=p,seed=seed,wave=wave,stage=slot,
                    goal=r(regions+slot*0x34+2,2) if slot>=0 else -1)
    assert slot>=0
    reg=regions+slot*0x34
    goal=r(reg+2,2)
    def advance(addr):
        write(stack,stop)
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(addr,stop,count=5_000_000)
        assert uc.reg_read(UC_X86_REG_EIP)==stop
    before=r(reg+5,1)
    write(0x58d6f8,113+elapsed)
    write(stack+4,reg)
    try:advance(0x43eec0)
    except Exception:
        print('at',hex(uc.reg_read(UC_X86_REG_EIP)))
        raise
    after=r(reg+5,1)
    goalState=r(regions+goal*0x34+5,1)
    delay=0
    while delay<31 and read(th+8)==4:
        advance(0x45cbd0)
        delay+=1
    return dict(owner=p,seed=seed,wave=wave,elapsed=elapsed,opcode=op,stage=slot,goal=goal,start=before,
                after=after,goalState=goalState,resumed=int(read(th+8)==8),delay=delay)
result=[]
for row in rows:
    if row[0]!='player':continue
    values=list(map(int,row[1:]))
    if routes:
        for wave in (11,9):
            for seed in (0,1,123456789,0xdeadbeef):
                result.append(attempt(*values,seed=seed,wave=wave))
        continue
    for seed in (0,1,123456789,0xdeadbeef):
        result.append(attempt(*values,seed=seed))
    for elapsed in (0,179,180):
        result.append(attempt(*values,seed=0,wave=11,elapsed=elapsed))
    for wave in (0,11):
        result.append(attempt(*values,seed=0,wave=wave,op=13))
    for elapsed in (4,5):
        result.append(attempt(*values,seed=0,wave=11,elapsed=elapsed,op=100))
assert (routes and result) or len(result)==33
dest.write_text(json.dumps(result,indent=2)+'\n')
print('PC projected interpreter and manager trials:',len(result))
