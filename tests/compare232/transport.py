"""Initialize the isolated PC routines from a matching 1.16.1 executable."""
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

from unicorn.x86_const import *
import sys
from collections import Counter

stack,stop,result=0x740000,0x730000,0x750000
unit,one,two=0x720000,0x721000,0x722000
def short(p,v): uc.mem_write(p,struct.pack('<H',v&65535))
def byte(p,v): uc.mem_write(p,bytes([v&255]))
def init(p,t):
    uc.mem_write(p,bytes(336))
    write(p+0xc,p+512)
    short(p+0x64,t);write(p+0xdc,0x20001|(4 if t==11 else 0))
    byte(p+0x4d,3);write(p+8,150<<8)
def call(addr,*args):
    write(stack,stop)
    for i,v in enumerate(args):write(stack+4*i+4,v)
    uc.reg_write(UC_X86_REG_ESP,stack)
    uc.emu_start(addr,stop,count=2800)
    assert uc.reg_read(UC_X86_REG_EIP)==stop,hex(uc.reg_read(UC_X86_REG_EIP))
    return uc.reg_read(UC_X86_REG_EAX)
def pos(u,x,y,frac=0):
    write(u+512+0x14,x+y*65536)
    write(u+0x2c,x*256+frac);write(u+0x30,y*256+frac)
init(unit,0);init(one,11);init(two,11)
write(0x6283f8,one);write(one+0x6c,two)
byte(0x660988+11,8);byte(0x664410,1)
write(0x662350+11*4,150*256)
write(0x6d5bfc,0x760000)
write(0x664080+4*11,0)
# The native rows provide terrain lookup results. Run the actual PC request
# branch and aircraft selection. Capture insertions without touching a real
# order pool, animation engine or UI.
def backend(cpu,addr,n,ctx):
    sp=cpu.reg_read(UC_X86_REG_ESP)
    ret=0
    if addr==0x49c9f0:cpu.reg_write(UC_X86_REG_EAX,1)
    elif addr==0x49cb60:cpu.reg_write(UC_X86_REG_EAX,reachable);ret=8
    elif addr==0x438e70:cpu.reg_write(UC_X86_REG_EAX,route);ret=8
    elif addr==0x474cf0:events.append(('resume',read(sp+4)));ret=16
    elif addr==0x4747c0:events.append(('resume',cpu.reg_read(UC_X86_REG_EBX)&255));ret=8
    elif addr==0x474790:
        events.append(('pickup',cpu.reg_read(UC_X86_REG_EBX)&255,read(sp+4),read(sp+8)))
        ret=8
    elif addr==0x475420:events.append(('activate',))
    cpu.reg_write(UC_X86_REG_ESP,sp+4+ret)
    cpu.reg_write(UC_X86_REG_EIP,read(sp))
for address in (0x49c9f0,0x49cb60,0x438e70,0x474cf0,0x4747c0,0x474790,0x475420):
    uc.hook_add(UC_HOOK_CODE,backend,begin=address,end=address)

stats=Counter()
for line in sys.stdin:
    if line[:2] not in ('P ','R '): continue
    tag,*row=line.split()
    row=list(map(int,row))
    if tag=='P':
        x,y,frac,ax,ay,bx,by,mode,prior,now=row
        pos(unit,x,y,frac);pos(one,ax,ay);pos(two,bx,by)
        byte(one+0x4d,111 if mode in (1,7) else 3)
        byte(two+0x4d,94 if mode in (6,7) else 3)
        write(one+8,(111 if mode==4 else 112 if mode==5 else 150)*256)
        write(one+0x5c,unit if mode==2 else 0);write(two+0x5c,unit if mode==3 else 0)
        uc.reg_write(UC_X86_REG_EBX,unit)
        assert call(0x4e6ef0,result)==1
        pc=[0,one,two].index(read(result))
        stats['selections']+=1;stats['prior_misses']+=pc!=prior
        assert pc==now,(row,pc)
    else:
        t,state,x,y,dx,dy,reachable,walkable,route,expected=row
        init(unit,t);pos(unit,x,y);byte(unit+0x4d,6)
        byte(0x664410+t,4);write(0x664080+t*4,0)
        write(unit+0x134,0x751000);byte(0x751008,4);write(0x751010,0x752000)
        byte(0x752005,state)
        short(0x760000+0x449fc+64,0 if walkable else 0x1ffd)
        for busy in (False,True):
            for queued in (False,True):
                write(unit+0x74,0x753000 if queued else 0)
                write(one+0x5c,0);write(two+0x5c,0)
                byte(one+0x4d,111 if busy else 3);byte(two+0x4d,94)
                write(one+8,150<<8)
                events=[]
                write(unit+0xdc,0x20001)
                pc=call(0x4e7420,unit,dx,dy)
                assert pc==expected,(row,busy,queued,pc,events)
                assert events==([('resume',6),('pickup',96,dx,dy),('activate',)] if expected else []),(events,row)
                assert bool(read(unit+0xdc)&0x8000000)==bool(expected)
                stats['requests']+=1;stats['started']+=pc
assert stats['selections']==23328 and stats['requests']>500 and stats['started']>0,stats
print('PASS',dict(stats))
