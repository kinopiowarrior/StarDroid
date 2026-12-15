"""1.16.1 scenario instructions. Supply core numeric fields via targets.cpp on stdin."""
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
for line in sys.stdin:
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
def test(op,ship,actor,n,v):
 info=[(ship,1050,870)]
 if v==2 and op!=86:info.append((ship,1234,870))
 info.extend((actor,1050-(512 if v==4 else 96),870+i*67) for i in range(n))
 w(0x58d2c8+2*46,int(ship==42),1);w(0x66ff74,len(info)*2);w(0x6bee6c,1);w(0x586554+8,int(ship==125))
 w(0x6284a0,0);w(0x6284a4,pos(2048,2048))
 for addr in [region]:
    for i,a in enumerate([0,0,2048,2048]):w(addr+4*i,a)
 for i,(kind,x,y) in enumerate(info,1):
    p=unit(i);sp=0x735100+64*i;uc.mem_write(p,bytes(336))
    w(p+12,sp);w(sp+0x14,pos(x,y));w(p+0x64,kind,2);w(p+0x4c,2,1);w(p+0x4d,156 if kind==125 else 6 if op==86 else 3,1)
    flags=3 if kind==125 else 5 if kind in (11,42,69) else 0x20001
    if i==1 and v==1:flags|=0x40000000
    if i==1 and v==2:
        if kind==125:flags|=0x400
        else:w(p+0x117,60,1)
    if i>1 and v==3:w(p+0x124,60,1)
    if i>1 and v==5:flags&=~1
    if i==1 and v==6:w(p+0x4d,111,1);w(p+0x4e,2,1)
    w(p+0xdc,flags);w(visible+4*(i-1),p)
 w(visible+4*len(info),0)
 if op==86:
    if n:w(unit(1)+0xb0,2,2)
    w(visible+4,0)
 for dim,base in [(1,0x66ff78),(2,0x6769b8)]:
    a=sorted((d[dim]+offset,i,side) for i,d in enumerate(info,1) for side,offset in [(0,-9),(1,9)])
    for j,(coord,i,side) in enumerate(a):
        w(base+8*j,i);w(base+8*j+4,coord);w(unit(i)+0x13c+(dim-1)*8+side*4,j)
 commands.clear()
 invoke({41:0x43c260,85:0x43c050,86:0x43bf00}[op],2)
 print('run',op,'ship=%d passenger=%d n=%d variant=%d enter=%d secondary=%d exit=%s'%(ship,actor,n,v,sum(k==92 and u==unit(1) for k,u,_ in commands),sum(k==92 and u==unit(2) for k,u,_ in commands),[(k,p&65535,p>>16) for k,u,p in commands if k!=92]))
commands=[]
for op in [41,85]:
 ship=125 if op==41 else 11
 for v in range(6):test(op,ship,0,1,v)
 test(op,ship,7,1,0);test(op,ship,0,5 if op==41 else 9,0)
test(85,125,0,1,0)
for n in [0,1]:
 for v in [0,2,6]:test(86,11,0,n,v)
for carrier in [42,69,125]:
 for n in [0,1]:test(86,carrier,0,n,0)
 if carrier!=125:
    for v in [0,3,4]:test(85,carrier,0,1,v)
for op,n in [(op,n) for op in [87,88] for n in [3,8,11]]:
 w(0x68c104,0x736000);w(0x735008,4);w(0x735010,2);w(0x57f0f0+8,0);w(0x57f1ec+4*n,4 if op==88 else 0)
 uc.mem_write(0x736004,bytes([op,n,82,36]))
 invoke(0x45b850,0x735000)
 print('vision','op='+str(op),'slot='+str(n),'minerals='+str(read(0x57f0f0+8)),'bits='+str(read(0x57f1ec+4*n)))
