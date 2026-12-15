"""Use the first-Medic registration from the PC's AI unit handler."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"compare236"))
from spell import *
from pathlib import Path
run(0x46d4c0,0)
write(0x6d11c8,1);write(0x6d5bfc,0x760000);write(0x69a604+8,0x732000)
w(0x57f1d4,64,2);w(0x57f1d6,64,2);write(0x6d1260,0x790000)
slot=0x6903bc+0x4e8*2
for k in range(44):
 byte((0x58ce24+48 if k<24 else 0x58f038+40)+k,1)
 byte((0x58cf44+48 if k<24 else 0x58f128+40)+k,1)
def select(uc,pc,size,unused):
 global order
 if pc==0x4752b0:order=(read(rr(UC_X86_REG_ESP)+4)&255,{a:2,t:1,0:0}[rr(UC_X86_REG_EAX)])
 else:order=(rr(UC_X86_REG_ECX)&255,0)
 rw(UC_X86_REG_EIP,stop)
for addr in (0x4752b0,0x475310):uc.hook_add(UC_HOOK_CODE,select,begin=addr,end=addr)
def register():
 # Invoke PC registration through its two computer-player checks. Stop
 # before worker, troop and construction orders are dispatched.
 saved=read(slot)
 byte(0x57eee8+36*2,1)
 write(stack,stop);rw(UC_X86_REG_ESP,stack);rw(UC_X86_REG_EAX,a);rw(UC_X86_REG_ECX,a)
 uc.emu_start(0x4a2830,0x4a2873,count=32)
 assert rr(UC_X86_REG_EIP)==0x4a2873 and read(slot)==(saved or a)
def compare(row):
 global order
 i,b,j,m,en,tf,th,ts,te,to,sid,af,ah,ash=row[:14]
 prep(a,i,2,af,ah,800,960);write(a+0x60,ash);byte(a+0x4d,2)
 write(a+0x134,0x70f000);w(a+0xa2,en*256,2)
 prep(t,j,2,tf,th,992,1024);write(t+0x60,ts);w(t+0xa2,te,2);byte(t+0x4d,to)
 if m==13:byte(t+0x121,2)
 if m in (18,19,20):byte(t+0x124,22)
 if sid:
    u=unit(7);prep(u,sid,2,1,x=992,y=1024);write(t+0x70,u);write(u+0x70,t)
 load_index([box(i,800,960),box(j,992,1024)])
 values=[]
 for designated,fast in ((True,0),(False,0),(True,1)):
    write(slot,0 if designated else unit(6))
    register()
    for flag in (0,1):
      for seed in (0,0x739ad25b):
        for campaign in (0,1):
            byte(0x690100+0x4e8*2,campaign*32);byte(0x690115+0x4e8*2,0)
            write(0x6957a0,flag);write(0x51ca14,seed)
            order=(0,0);run(0x4a13c0,a,(fast,))
            values.extend(order)
 return values
for line in sys.stdin:
 if not line.startswith('q '):continue
 row=list(map(int,line.split()[1:]))
 if row[0]==34 and row[3] in (10,13,18,19,20,21):print(*row,*compare(row))
