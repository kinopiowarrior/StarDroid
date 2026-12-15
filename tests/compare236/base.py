"""Host-side test support for decision and response probes against PC 1.16.1."""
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
# A single real footprint for each stock unit type, or the same footprint
# with a second indexed unit on the other side of the map.
stack,sprite,region,stop=0x740000,0x724000,0x720000,0x730000
def unit(i):return 0x59cb58+336*i
def load_unit(i,t,x,y,b):
    write(unit(i)+0x64,t)
    write(unit(i)+12,sprite+64*i)
    write(sprite+64*i+0x14,x|(y<<16))
    uc.mem_write(0x6617c8+8*t,struct.pack('<hhhh',*b))
    return (x-b[0],y-b[1],x+b[2],y+b[3])
def load_index(boxes):
    write(0x66ff74,2*len(boxes))
    for dim,base in enumerate((0x66ff78,0x6769b8)):
        buckets=sorted((box[dim+side*2],i,side) for i,box in enumerate(boxes,1) for side in (0,1))
        for j,(value,i,side) in enumerate(buckets):
            write(base+8*j,i);write(base+8*j+4,value)
            write(unit(i)+0x13c+dim*8+side*4,j)

def byte(a,v):
    uc.mem_write(a,bytes([v & 255]))
def run(addr,eax,args=(),ebx=0):
    write(0x6bee64,0);write(0x6bee6c,0)
    write(stack,stop)
    for i,v in enumerate(args):write(stack+4*(i+1),v)
    uc.reg_write(UC_X86_REG_ESP,stack);uc.reg_write(UC_X86_REG_EAX,eax);uc.reg_write(UC_X86_REG_EBX,ebx)
    # Group terrain orders can search the full region graph on a 128x128
    # map. Use the unit-pass cap for the command handler only.
    uc.emu_start(addr,stop,count=20_000_000 if addr==0x4c2320 else 80_000)
    if uc.reg_read(UC_X86_REG_EIP)!=stop:raise RuntimeError(hex(uc.reg_read(UC_X86_REG_EIP)))
    return uc.reg_read(UC_X86_REG_EAX)
import os
root=Path(os.environ["STARDROID_CHECK236"])
def fill(kind,start):
    d=(root/'dat'/f'{kind}.dat').read_bytes()
    off=0
    for j in range(80):
        a=start+j*12;dest,sz,num=read(a),read(a+4),read(a+8)
        assert 0x400000<=dest<0x700000 and 0<sz<=12 and 0<num<2000,(kind,hex(a),hex(dest),sz,num,off)
        n=sz*num
        uc.mem_write(dest,d[off:off+n]);off+=n
        if off>=len(d):break
    assert off==len(d),(kind,off,len(d))
for name,a0 in zip(('units','weapons','orders','techdata','upgrades','sprites','images'),(0x513c30,0x513868,0x513ec8,0x5137d8,0x5136e0,0x513fb8,0x514010)):fill(name,a0)
def w(a,v,n=4):uc.mem_write(a,(v%(1<<(n*8))).to_bytes(n,'little'))
def r(a,n=4):return int.from_bytes(uc.mem_read(a,n),'little')
rw,rr=uc.reg_write,uc.reg_read
a,t=unit(1),unit(2)
def prep(u,i,owner,flags,hp=None,x=640,y=480):
    sp=sprite+64*((u-unit(0))//336)
    uc.mem_write(u,bytes(336))
    if hp is None:hp=read(0x662350+i*4)
    for off,n,v in [(0x4c,1,owner),(0x4d,1,3),(0x64,2,i),(8,4,hp),(0xdc,4,flags),(0xa2,2,200*256),(12,4,sp),(0x28,4,x+y*65536),(0xe4,4,0xffffffff)]:w(u+off,v,n)
    w(sp+0x14,x+y*65536);w(sp+0xc,255,1);w(sp+10,owner,1)
for i in range(12):
    for j in range(12):byte(0x58d634+12*i+j,int({i,j}!={0,1}))
byte(0x58f440,1)
