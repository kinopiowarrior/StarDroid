from pathlib import Path
import os,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'compare236'))
from spell import *
run(0x46d4c0,0)
write(0x6d11c8,1);write(0x6d5bfc,0x760000);write(0x69a604+8,0x732000)
w(0x57f1d4,64,2);w(0x57f1d6,64,2);write(0x6d1260,0x790000)
for pl in (2,3):
 byte(0x58d634+pl*12+1,0);byte(0x58d634+12+pl,0)
 for k in range(44):
    byte((0x58ce24+24*pl if k<24 else 0x58f038+20*pl)+k,1)
    byte((0x58cf44+24*pl if k<24 else 0x58f128+20*pl)+k,1)
def select(uc,pc,size,unused):
 global picked
 sp=rr(UC_X86_REG_ESP)
 if pc==0x474c70:
    # Queued movement after a Queen casts. Do not replace the spell.
    assert picked[0] and read(sp+8)==6
    rw(UC_X86_REG_ESP,sp+24);rw(UC_X86_REG_EIP,read(sp));return
 if pc==0x4752b0:
    who=rr(UC_X86_REG_EAX)
    actor=rr(UC_X86_REG_ESI)
    order=read(sp+4)&255
    assert actor==current,(hex(actor),hex(current),order)
    picked=(order,{0:0,a:2,t:1,b:3}[who])
    byte(actor+0x4d,order);write(actor+0x5c,who)
    if who:write(actor+0x58,read(read(who+12)+0x14))
    rw(UC_X86_REG_ESP,sp+8)
 else:
    picked=(rr(UC_X86_REG_ECX)&255,0)
    rw(UC_X86_REG_ESP,sp+4)
 rw(UC_X86_REG_EIP,read(sp))
for pc in [0x4752b0,0x475310,0x474c70]:uc.hook_add(UC_HOOK_CODE,select,begin=pc,end=pc)
b=unit(3)
def decide(u,fast):
 global current,picked
 current=u
 picked=(0,0)
 run(0x4a13c0,u,(fast,))
 return picked
def live(z):
 i,l,j,m,en,tf,th,ts,te,order,sid,af,ah,ash,ao,at,bf,bh,bsh,bo,bt,flight=z
 x,y=800,960
 support=10<=m<50
 split=m in (6,7)
 prep(a,i,2,af,ah,x,y)
 write(a+0x60,ash);byte(a+0x4d,2);write(a+0x134,0x70f000);w(a+0xa2,en*256,2)
 boxes=[box(i,x,y)]
 prep(t,j,2 if support else 1,tf,th,x+192,y+64)
 write(t+0x60,ts);w(t+0xa2,te,2);byte(t+0x4d,order)
 if m in (2,3):write(t+0x5c,a)
 if m in (11,12,13,14,15,16,17,18):
    byte(t+{11:0x123,12:0x126,13:0x121,14:0x116,15:0x11a,16:0x118,17:0x117,18:0x124}[m],2 if m in (11,13) else 1 if m==12 else 30)
    if m==12:byte(t+0x127,30)
 if m in (52,53,54,55):byte(t+0x121,8 if m<54 else 4)
 if m in (56,57,58,59):byte(t+0x123,8 if m<58 else 4)
 if m in (60,61):byte(t+0x125,2)
 if sid:
    sub=unit(7);prep(sub,sid,1,1,x=x+192,y=y+64)
    write(t+0x70,sub);write(sub+0x70,t)
 boxes.append(box(j,x+192,y+64))
 if l>=0:
    prep(b,l,3 if split else 2,bf,bh,x,y+128)
    write(b+0x60,bsh);byte(b+0x4d,2);write(b+0x134,0x70f100);w(b+0xa2,200*256,2)
    boxes.append(box(l,x,y+128))
 load_index(boxes)
 vals=[]
 for flag in (0,1):
    for seed in ((292,) if os.getenv("SPECIAL238") else (0,0x739ad25b)):
        for campaign in ((m&1,) if m>=50 else (0,1)):
            for fast in (0,1):
                for actor in (a,b):
                    byte(actor+0x4d,2);write(actor+0x5c,0);write(actor+0x58,0);byte(actor+0x92,0)
                byte(t+0x92,0)
                for pl in (2,3):
                    byte(0x690100+0x4e8*pl,campaign*32);byte(0x690115+0x4e8*pl,0)
                write(0x6957a0,flag);write(0x51ca14,seed)
                first=decide(a,fast)
                reserve=r(t+0x92,1)
                second=decide(b,fast) if l>=0 else (0,0)
                vals.extend([*first,*second,reserve])
 return vals
for l in sys.stdin:
 if not l.startswith('q '):continue
 z=list(map(int,l.split()[1:]))
 try:print(*z,*live(z))
 except Exception as err:print(z,hex(rr(UC_X86_REG_EIP)),file=sys.stderr);raise
