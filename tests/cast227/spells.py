"""Check in-flight spell orders with the PC 1.16.1 routines, using stock attributes read from stdin."""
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
rows=[]
for line in sys.stdin:
    k=line[:1]
    if k not in "uwotevs" or line[1]!=' ':continue
    d=list(map(int,line.split()[1:]))
    i=d[0]
    if k=='u':
        units[i]=d
        for addr,n,v in zip([0x664080,0x6637a0,0x662350,0x664410,0x660988,0x662098,0x6636b8,0x6616e0],[4,1,4,1,1,1,1,1],d[1:]):w(addr+i*n,v,n)
    if k=='o':
        for addr,v in zip([0x664b00,0x665880,0x664e00,0x665400],d[1:]):w(addr+i,v,1)
    if k=='w':
        for addr,v in zip([0x657998,0x656568],d[1:]):w(addr+i*2,v,2)
    if k=='e':w(0x656380+i*2,d[1],2)
    if k=='s':w(0x6647b0+i,d[1],1)
    if k=='v':rows.append(d)
def unit(p,i,owner,hp,flags,energy,stasis):
    uc.mem_write(p,bytes(336))
    sp=0x750000+p-a
    for off,n,v in [(0x4c,1,owner),(0x4d,1,3),(0x64,2,i),(8,4,hp),(0xdc,4,flags),(0xa2,2,energy*256),(0x119,1,stasis),(12,4,sp),(0x28,4,1230+1110*65536),(0xe4,4,0xffffffff)]:w(p+off,v,n)
    w(sp+0x14,1230+1110*65536);w(sp+0xc,255,1)

prev=None
for row in rows:
    player,actor,order,target,variant,ai,flags,owner,energy,shield,native=row
    if (actor,player,order)!=prev:
        unit(a,actor,player,units[actor][3],1,200,0)
        w(a+0x4d,order,1);w(a+0x134,0x740000 if ai else 0);w(a+0x58,1230+1110*65536)
        prev=(actor,player,order)
    w(a+0x5c,t if target!=228 else 0)
    if target!=228:
        if variant==0:unit(t,target,owner,units[target][3],flags,0,0)
        w(t+0xdc,flags);w(t+0x4c,owner,1)
        w(t+0xa2,energy,2);w(t+0x60,shield)
        state=bytearray(16)
        offset={3:0x118,4:0x116,5:0x121,6:0x11a,7:0x117,8:0x124,15:0x121}.get(variant)
        if offset:state[offset-0x116]=1<<player if variant==15 else 1
        uc.mem_write(t+0x116,bytes(state))
    w(stack,stop);rw(UC_X86_REG_ESP,stack);rw(UC_X86_REG_EDI,a)
    uc.emu_start(0x492140,stop,count=500)
    assert rr(UC_X86_REG_EIP)==stop
    print(*row,1-int(bool(rr(UC_X86_REG_EAX))))
