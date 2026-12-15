"""Match each observed native state to the original decision routine."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"compare236"))
from spell import *
run(0x46d4c0,0)
write(0x6d11c8,1)
write(0x6d5bfc,0x760000);write(0x69a604+8,0x732000)
w(0x57f1d4,64,2);w(0x57f1d6,64,2);write(0x6d1260,0x790000)
def selector(uc,pc,size,unused):
 global picked
 if pc==0x4752b0:
    actor=rr(UC_X86_REG_ESI)
    assert actor==a
    who=rr(UC_X86_REG_EAX)
    picked=(read(rr(UC_X86_REG_ESP)+4)&255,int(who==t) if not who or who==t else 2)
 else:
    picked=(rr(UC_X86_REG_ECX)&255,0)
 rw(UC_X86_REG_EIP,stop)
for pc in (0x4752b0,0x475310):uc.hook_add(UC_HOOK_CODE,selector,begin=pc,end=pc)
last=None
def technologies(skip):
 global last
 if skip==last:return
 for k in range(44):
    byte((0x58ce24+48 if k<24 else 0x58f038+40)+k,1)
    byte((0x58cf44+48 if k<24 else 0x58f128+40)+k,int(k!=skip))
 last=skip
def state(n,fields,player,x,y):
    flags,hp,sh,en,tid=fields
    u=unit(n)
    prep(u,tid,player,flags,hp,x,y)
    write(u+0x60,sh)
    w(u+0xa2,en,2)
    return box(tid,x,y)
def area(row):
 global picked
 i,j,k,m,skip,order,sid,ao,at=row[:9]
 technologies(skip)
 boxes=[state(1,row[9:14],2,800,960),state(2,row[14:19],1,992,960),state(3,row[19:24],2,800,1088)]
 byte(a+0x4d,2);write(a+0x134,0x70f000)
 byte(t+0x4d,order)
 if order==10:write(t+0x5c,unit(3))
 if sid:
    sub=unit(7);prep(sub,sid,1,1,x=992,y=960)
    write(t+0x70,sub);write(sub+0x70,t)
 if m!=2:
    for n,y in enumerate([896,960,1024],4):
        boxes.append(state(n,row[24:],1,1056,y))
        if m==1:write(unit(n)+0xe4,251)
        if m==3:byte(read(unit(n)+12)+12,251)
 load_index(boxes)
 values=[]
 for flag in (0,1):
    for seed in (0,0x739ad25b):
        for campaign in ((1,)if i==45 else (0,1)):
            for fast in (0,1):
                byte(0x690100+0x4e8*2,campaign*32);byte(0x690115+0x4e8*2,0)
                write(0x6957a0,flag);write(0x51ca14,seed)
                picked=(0,0);run(0x4a13c0,a,(fast,))
                values.extend(picked)
 return values
if __name__=='__main__':
 for line in sys.stdin:
    if not line.startswith('p '):continue
    z=list(map(int,line.split()[1:]))
    try:print(*z,*area(z))
    except Exception:print(z,hex(rr(UC_X86_REG_EIP)),file=sys.stderr);raise
