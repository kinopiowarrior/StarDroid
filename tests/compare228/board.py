"""1.16.1 scenario instructions. Supply core numeric fields via targets.cpp on stdin."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path("tests/compare226").resolve()))
from ai_ref import *
from unicorn.x86_const import *
import sys
stack=0x7ff000
stop=0x7fc000
region=0x730000
visible=0x730100
def w(p,v,n=4):uc.mem_write(p,(v%(1<<(8*n))).to_bytes(n,'little'))
def pos(x,y):return (y<<16)|x
def unit(i):return 0x59cb58+336*i
rr=uc.reg_read
rw=uc.reg_write
inputs=sys.stdin.readlines()
for line in inputs:
 if not line.startswith('u '):continue
 i,flags,race,hp,need,gives,*_=map(int,line.split()[1:])
 for addr,v,n in [(0x664080,flags,4),(0x6637a0,race,1),(0x664410,need,1),(0x660988,gives,1)]:w(addr+n*i,v,n)
def hook(uc,addr,size,_):
 st=rr(UC_X86_REG_ESP)
 def done(n,r=0):
    rw(UC_X86_REG_ESP,st+4+n);rw(UC_X86_REG_EIP,read(st));rw(UC_X86_REG_EAX,r)
 if addr==0x42ff80:done(0,visible) # list of units inside test rectangle
 elif addr==0x474810:
    commands.append((rr(UC_X86_REG_ECX)&255,read(st+8),read(st+4)));done(12,1)
 elif addr==0x4745f0:
    commands.append((rr(UC_X86_REG_EBX)&255,read(st+8),read(st+4)));done(8,1)
 elif addr==0x475000:done(0)
 elif addr==0x45b860 and read(0x735008)==7:uc.emu_stop()
for addr in (0x42ff80,0x474810,0x4745f0,0x475000,0x45b860):uc.hook_add(UC_HOOK_CODE,hook,None,addr,addr)
def invoke(addr,param):
 for n,v in enumerate([stop,param]):w(stack+n*4,v)
 rw(UC_X86_REG_EAX,region);rw(UC_X86_REG_ESP,stack)
 try:uc.emu_start(addr,stop,count=200000)
 except Exception as e:print('FAILED',hex(addr),hex(rr(UC_X86_REG_EIP)),e);raise
 assert rr(UC_X86_REG_EIP) in (stop,0x45b860)

commands=[]
for line in inputs:
 if not line.startswith('r '):continue
 op,v,got,*coords=map(int,line.split()[1:])
 info=[coords[i:i+8] for i in range(0,24,8)]
 w(0x58d2c8+2*46,1,1);w(0x66ff74,len(info)*2);w(0x6bee6c,1);w(0x586554+8,int(any(k[0]==125 for k in info)))
 w(0x6284a0,0);w(0x6284a4,pos(2048,2048))
 for i,a in enumerate([1002,1002,1046,1046]):w(region+4*i,a)
 w(visible,unit(3));w(visible+4,0)
 for i,(kind,flags,x,y,*_) in enumerate(info,1):
    p=unit(i);sp=0x735100+64*i;uc.mem_write(p,bytes(336))
    w(p+12,sp);w(sp+0x14,pos(x,y));w(p+0x64,kind,2);w(p+0x4c,2,1);w(p+0x4d,156 if kind==125 else 3,1)
    if i==1 and v==2:w(p+0x117,5,1)
    w(p+0xdc,flags)
 for dim,base in [(0,0x66ff78),(1,0x6769b8)]:
    a=[];seen=set()
    for i in coords[24+6*dim:30+6*dim]:
        side=int(i in seen);seen.add(i)
        a.append((info[i-1][4+2*dim+side],i,side))
    assert len(a)==6 and sorted(j[0] for j in a)==[j[0] for j in a]
    for j,(coord,i,side) in enumerate(a):
        w(base+8*j,i);w(base+8*j+4,coord);w(unit(i)+0x13c+dim*8+side*4,j)
 commands.clear()
 invoke({41:0x43c260,85:0x43c050}[op],2)
 assert len(commands)<=1 and all(k==92 for k,u,p in commands)
 pick=next((i for i in [1,2] if commands and commands[0][1]==unit(i)),0)
 print(op,v,info[0][0],info[1][0],*info[0][2:4],*info[1][2:4],got,pick)
