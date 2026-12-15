"""Load a matching 1.16.1 PC executable and trace cursor order dispatch and error paths."""
import argparse
import hashlib
import json
from pathlib import Path
import struct

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EIP, UC_X86_REG_ESP

EXPECTED = 'ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('executable', type=Path)
parser.add_argument('--output', type=Path)
args = parser.parse_args()
data = args.executable.read_bytes()
if hashlib.sha256(data).hexdigest() != EXPECTED:
    parser.error('This fixture requires the supported PC 1.16.1 executable.')

uc = Uc(UC_ARCH_X86, UC_MODE_32)
uc.mem_map(0x400000,0x400000)
pe = struct.unpack_from('<I',data,0x3c)[0]
count = struct.unpack_from('<H',data,pe+6)[0]
headers = pe+24+struct.unpack_from('<H',data,pe+20)[0]
for i in range(count):
    offset = headers+40*i
    rva, length, pos = struct.unpack_from('<III',data,offset+12)
    if length:
        uc.mem_write(0x400000+rva,data[pos:pos+length])

def write(address,value):
    uc.mem_write(address,struct.pack('<I',value & 0xffffffff))

def read(address):
    return struct.unpack('<I',uc.mem_read(address,4))[0]

stop=0x7fc000
clock_address=0x7fd000
from unicorn.x86_const import *
from collections import Counter
import sys
stack=0x7ff000
def w(a,v,n=4):uc.mem_write(a,(v%(1<<(n*8))).to_bytes(n,'little'))
rr=uc.reg_read
rw=uc.reg_write
a,t=0x59cca8,0x59cdf8
units={}
rows=[];positions=[]
for line in sys.stdin:
    k=line[:1]
    if k not in "uwotebp" or line[1]!=' ':continue
    d=list(map(int,line.split()[1:]))
    i=d[0]
    if k=='p':positions.append(d)
    if k=='b':
        for j,x in enumerate(d[1:]):w(0x6617c8+i*8+2*j,x,2)
    if k=='u':
        units[i]=d
        for addr,n,v in zip([0x664080,0x6637a0,0x662350,0x664410,0x660988,0x662098,0x6636b8,0x6616e0],[4,1,4,1,1,1,1,1],d[1:]):w(addr+i*n,v,n)
    if k=='o':
        for addr,v in zip([0x664b00,0x665880,0x664e00,0x665400],d[1:]):w(addr+i,v,1)
    if k=='w':
        for addr,v in zip([0x657998,0x656568],d[1:]):w(addr+i*2,v,2)
        for addr,v in zip([0x656a18,0x657470],d[3:]):w(addr+i*4,v)
    if k=='e':w(0x656380+i*2,d[1],2)
    if k=='t':rows.append(d)
def unit(p,i,owner,hp,flags,energy,stasis):
    uc.mem_write(p,bytes(336))
    sp=0x750000+p-a
    for off,n,v in [(0x4c,1,owner),(0x4d,1,3),(0x64,2,i),(8,4,hp),(0xdc,4,flags),(0xa2,2,energy*256),(0x119,1,stasis),(12,4,sp),(0x28,4,1230+1110*65536),(0xe4,4,0xffffffff)]:w(p+off,v,n)
    w(sp+0x14,1230+1110*65536);w(sp+0xc,255,1)
def hook(uc,addr,size,_):
    global err,sound,pkt,ack,seen,linked
    if addr==0x48f4d0:ack=1
    if addr in (0x48ca10,0x48f4d0,0x46dd80,0x49cbb0):
        st=rr(UC_X86_REG_ESP);rw(UC_X86_REG_EIP,read(st));rw(UC_X86_REG_ESP,st+4+{0x46dd80:4}.get(addr,0))
        if addr in (0x46dd80,0x49cbb0):rw(UC_X86_REG_EAX,1)
    elif addr==0x48ee30:
        err=rr(UC_X86_REG_EDI)&65535;sound=rr(UC_X86_REG_ESI)&65535
        st=rr(UC_X86_REG_ESP);rw(UC_X86_REG_EIP,read(st));rw(UC_X86_REG_ESP,st+4)
    elif addr in (0x46f891,0x46f963):
        err=read(rr(UC_X86_REG_EBP)-12)&65535;uc.emu_stop()
    elif addr==0x4c0300:
        pkt=rr(UC_X86_REG_EDX)&255;seen=read(rr(UC_X86_REG_ESP)+12)&65535;linked=int(rr(UC_X86_REG_ESI)!=0);uc.emu_stop()
for addr in (0x48ca10,0x48f4d0,0x46dd80,0x49cbb0,0x48ee30,0x46f891,0x46f963,0x4c0300):
    uc.hook_add(UC_HOOK_CODE,hook,None,addr,addr)
write(0x597208,a);write(0x597248,a);write(0x6d1220,0x770000)
unit(t+336,6,0,1,1,0,0)
assert len(rows)==len(positions)
for row,(ax,ay,tx,ty,second,bx,by) in zip(rows,positions):
    scenario,actor,order,mode,target,owner,flags,hp,energy,native,ne,length,af,stasis=row
    unit(a,actor,0,units[actor][3],af,energy,0)
    if scenario==6:w(a+0x117,60,1)
    if scenario==12:w(a+0x119,60,1)
    if scenario in (13,14):
        for j in range(scenario-6):
            unit(0x59cb58+336*(4+j),0,0,40*256,1,0,0)
            w(a+0xb0+2*j,4+j,2)
    def locate(p,x,y):
        w(p+0x28,x+(y<<16));w(read(p+12)+0x14,x+(y<<16))
    def put_actor(p,i,x,y,turret):
        locate(p,x,y)
        if i in (5,3,25,30):
            unit(turret,i+1,0,1,1,0,0);locate(turret,x,y)
            w(p+0x70,turret);w(turret+0x70,p)
    put_actor(a,actor,ax,ay,t+336)
    write(0x59720c,0)
    if second!=228:
        b=t+336*2
        unit(b,second,0,units[second][3],1|(16 if second==103 else 0),0,0)
        put_actor(b,second,bx,by,t+336*3);write(0x59720c,b)
    if scenario==18:w(a+8,hp)
    fog=scenario==7 and target!=228
    if target!=228 and not fog:unit(t,target,owner,hp,flags,0,stasis);locate(t,tx,ty)
    for addr in [0x641691,0x641692,0x641693]:w(addr,order,1)
    # Cursor setup at 423B40/70/D0, 423FAF, 423FF7, 424380.
    w(0x641691,{8:14,79:6,34:6,27:6,94:6,95:23}.get(order,order),1)
    w(0x641693,{8:9,79:80,34:35,27:28,94:6,95:23,113:114}.get(order,order),1)
    if order==19:
        rw(UC_X86_REG_ESP,stack);uc.emu_start(0x4242c0,0x4242f2,count=50)
        assert rr(UC_X86_REG_EIP)==0x4242f2
    if order==8:
        rw(UC_X86_REG_ESP,stack)
        uc.emu_start(0x424380,0x424405,count=800)
        assert rr(UC_X86_REG_EIP)==0x424405
    w(0x641694,1,1)
    w(0x57f1d4,64,2);w(0x6d1260,0x764000);w(0x764000+(ty//32*64+tx//32)*4,{8:0,9:0x10000,10:0x400000}.get(scenario,0x10000))
    for i,v in enumerate([stop,tx,ty,a if scenario==18 else t if target!=228 and not fog else 0,target if fog else 228]):w(stack+i*4,v)
    rw(UC_X86_REG_ESP,stack)
    err=sound=pkt=seen=linked=-1;ack=0
    try:uc.emu_start(0x46f5b0,stop,count=4000)
    except Exception as exc: print('error',order,hex(rr(UC_X86_REG_EIP)),str(exc));continue
    print(*row,pkt,err,sound,ack,seen,linked)
