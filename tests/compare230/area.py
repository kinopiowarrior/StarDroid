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
def search(expand,edges):
    write(0x6bee64,0);write(0x6bee6c,0)
    write(stack,stop);write(stack+4,region)
    uc.mem_write(region,struct.pack("<hhhh",*edges))
    uc.reg_write(UC_X86_REG_ESP,stack)
    uc.reg_write(UC_X86_REG_EAX,region)
    uc.emu_start(0x4308a0 if expand else 0x42ff80,stop,count=1200)
    assert uc.reg_read(UC_X86_REG_EIP)==stop
    out=uc.reg_read(UC_X86_REG_EAX)
    return int(any(read(out+4*i)==unit(1) for i in range(3) if all(read(out+4*j)!=0 for j in range(i))))
num,prior,wrong=Counter(),Counter(),Counter()
for line in sys.stdin:
    if line.startswith("B "):
        t,maxw,maxh,extra,*b=map(int,line.split()[1:])
        write(0x6bee68,maxw);write(0x6bb930,maxh)
        box=load_unit(1,t,1024,1024,b)
        load_index([box,load_unit(2,0,1700,1024,[8,9,8,10])] if extra else [box])
    if line.startswith("A "):
        l,y,r,d,before0,before1,after0,after1=map(int,line.split()[1:])
        for ex,old,actual in ((0,before0,after0),(1,before1,after1)):
            answer=search(ex,(l,y,r,d))
            num[ex]+=1
            prior[ex]+=answer!=old
            if actual!=answer:
                wrong[ex]+=1
                if wrong[ex]<=5:print("MISMATCH",ex,t,b,l,y,r,d,actual,answer)
print("PC areas",dict(num),"previous differences",dict(prior),"remaining",dict(wrong))
assert sum(num.values())==120384 and sum(wrong.values())==0

uc.hook_add(UC_HOOK_CODE,lambda u,pc,size,ctx:u.emu_stop(),begin=stop,end=stop)
def call(pc,eax,args,until=stop):
    write(0x6bee64,0);write(0x6bee6c,0)
    for i,v in enumerate([stop]+args):write(stack+4*i,v)
    uc.reg_write(UC_X86_REG_ESP,stack);uc.reg_write(UC_X86_REG_EAX,eax)
    uc.emu_start(pc,until,count=2000)
    assert uc.reg_read(UC_X86_REG_EIP) in (stop,until),hex(uc.reg_read(UC_X86_REG_EIP))
    return uc.reg_read(UC_X86_REG_EIP)==until
def setloc(radius):
    uc.mem_write(region,struct.pack("<iiii",1024-radius,1024-radius,1024+radius,1024+radius))
target=unit(1)
for kind in (11,42,69,125):
    for radius in (2,90):
        for flags in (1,0x40000001):
            for sacs in (0,1):
                uc.mem_write(target,bytes(336))
                load_index([load_unit(1,kind,1024,1024,[20,20,20,20])])
                write(target+0x4c,2|(3<<8));write(target+0xdc,flags)
                uc.mem_write(0x660988+kind,bytes([8]))
                uc.mem_write(0x58d2c8+2*46,bytes([sacs]))
                setloc(radius)
                yes=call(0x43bf00,region,[2],0x4745f0)
                assert yes==(radius==90 and flags==1 and (kind!=42 or sacs)),(kind,radius,flags,sacs)
                if yes:
                    sp=uc.reg_read(UC_X86_REG_ESP)
                    assert uc.reg_read(UC_X86_REG_EBX)&255==112
                    assert read(sp+8)==target and read(sp+4)==1024+1024*65536
# Store an inverted generic target, then ask the real patrol script to resolve it.
uc.mem_write(region,struct.pack("<iiii",803,914,406,301))
uc.reg_write(UC_X86_REG_ECX,2)
call(0x446b10,region,[])
write(target+0xdc,0x20001)
for radius in (2,90):
    setloc(radius)
    assert call(0x43c330,region,[2],0x4745f0)==(radius==90)
    if radius==90:
        sp=uc.reg_read(UC_X86_REG_ESP)
        assert read(sp+4)==605+608*65536
    for stance in (0,2):
        uc.reg_write(UC_X86_REG_ESI,3)
        key=0x58d634+12*3+2
        uc.mem_write(key,bytes([1]))
        call(0x4a0e20,region,[stance])
        assert uc.mem_read(key,1)[0]==(stance if radius==90 else 1)
    left=(1024-radius)*65537;right=(1024+radius)*65537
    assert call(0x43be50,0,[2,left,right,187],0x474810)==(radius==90)
# Rescue Passive up to the first qualifying visitor, including all four edges.
subject=unit(2)
load_unit(2,0,1024,1024,[8,9,8,10])
write(target+0x4c,0);write(0x57eee8,2)
for axis in range(2):
    for sign in (1,-1):
        for off in (-1,0,1,2):
            x=y=1024
            if axis:y+=sign*(64+(9 if sign>0 else 10)+off)
            else:x+=sign*(72+off)
            load_index([load_unit(1,0,x,y,[8,9,8,10]),load_unit(2,0,1024,1024,[8,9,8,10])])
            write(subject+0x4c,3); write(subject+0x54,0)
            assert call(0x4a1ef0,subject,[],0x4a1f70)==(off<0 or sign<0 and off==0)
print('PASS 32 carrier exits, 8 script area and 16 rescue boundary cases')
