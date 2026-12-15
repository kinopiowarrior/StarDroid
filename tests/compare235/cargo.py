"""Compare objective pickups, hidden orders and transport rejection using PC 1.16.1."""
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
    uc.emu_start(addr,stop,count=3000)
    if uc.reg_read(UC_X86_REG_EIP)!=stop:raise RuntimeError(hex(uc.reg_read(UC_X86_REG_EIP)))
    return uc.reg_read(UC_X86_REG_EAX)
item=unit(3)
checked=misses=0;rest=[];groups=[]
for line in sys.stdin:
    fields=line.split()
    if not fields:continue
    if fields[0]=="GROUP":groups.append(tuple(map(int,fields[1:])))
    if fields[0]=="WORKER":
        t,maxw,maxh,*dims=map(int,fields[1:])
        write(0x6bee68,maxw);write(0x6bb930,maxh)
        box=load_unit(1,t,1024,1024,dims)
        write(0x664080+4*t,8);load_index([box])
    if fields[0]=="AREA":
        kind,x,y,mode,prior,after=map(int,fields[1:])
        write(item+0x64,kind);byte(item+0x4c,1)
        byte(unit(1)+0x4c,int(mode==1));write(unit(1)+0xc0,item if mode==2 else 0)
        write(unit(1)+0xdc,[1,1,1,0,17,0x40000001][mode])
        uc.mem_write(region,struct.pack("<hhhh",1000+x,1000+y,1048+x,1048+y))
        result=run(0x4e8280,region,[item],0x440930)
        if result!=(unit(1) if after else 0):raise RuntimeError((t,fields,result))
        checked+=1;misses+=prior!=after
    if fields[0] in ('ITEM','RIDE'):rest.append((fields[0],list(map(int,fields[1:]))))
if checked!=27000 or not misses:raise RuntimeError((checked,misses))
print("PASS",checked,"PC objective and worker cases,",misses,"previous differences")
# Capture reveal and skip graphics. An empty unit index models no nearby workers.
def intercepted(u,addr,size,ctx):
    sp=u.reg_read(UC_X86_REG_ESP)
    if addr==0x4e6490:
        assert u.reg_read(UC_X86_REG_EDI)==item
        byte(sprite+14,read(sprite+14)&~32)
    if addr==0x4e6ef0:
        write(read(sp+4),unit(2))
    if addr==0x4e6e00:
        assert u.reg_read(UC_X86_REG_EAX)==unit(2) and read(sp+4)==item
    u.reg_write(UC_X86_REG_EAX,int(addr==0x4e6ef0))
    u.reg_write(UC_X86_REG_EIP,read(sp))
    u.reg_write(UC_X86_REG_ESP,sp+4+(4 if addr in (0x4e6ef0,0x4e6e00) else 12 if addr==0x477160 else 0))
for a in (0x4e6490,0x497880,0x4e6ef0,0x4e6e00,0x477160):
    uc.hook_add(UC_HOOK_CODE,intercepted,begin=a,end=a)
def prep():
    load_index([])
    uc.mem_write(item,bytes(336));write(item+12,sprite);byte(sprite+14,32)
    write(sprite+0x14,1024+(1024<<16))
    write(0x64b2e0,0x726000);write(0x64b2e4,0x726000)
    uc.mem_write(0x726000,bytes(24))
for tag,record in rest:
    prep()
    if tag=="ITEM":
        kind,got,stage,timer,hidden=record
        write(item+0x64,kind);byte(item+0x4d,17 if kind==215 else 97)
        run(0x4ebed0,item)
        actual=(read(item+0x4d)&255,read(item+0x4e)&255,read(item+0xac)&65535,(read(sprite+14)>>5)&1)
        if actual!=(got,stage,timer,hidden):raise RuntimeError((record,actual))
    else:
        owner,timer,got,left=record
        write(item+0xdc,0x41);byte(item+0x4c,owner);byte(item+0x4d,96);byte(item+0x85,timer)
        run(0x4ebed0,item)
        actual=(read(item+0x4d)&255,read(item+0x85)&255)
        if actual!=(got,left):raise RuntimeError((record,actual))
if len(rest)!=25:raise RuntimeError(len(rest))
prep();byte(item+0x4d,96);write(item+0x58,708+(1100<<16))
run(0x4e7b70,item)
if read(item+0x5c)!=0 or read(item+0x58)!=708+(1100<<16):raise RuntimeError("invalid transport retained")
print("PASS 15 PC hidden objectives, 10 loaded orders and rejected pickup")

# Check actual winner in three-way contests. Slots are stable even when
# the first candidate is incomplete or owns the flag.
item=unit(4)
table=(-36,-35,-34,-19,-3,0,6,15,26,32,34,35,36)
uc.mem_write(region,struct.pack("<hhhh",1000,1000,1048,1048))
for i,t in enumerate((7,41,64)):
    byte(unit(i+1)+0x4c,i)
    write(0x664080+4*t,8)
    write(unit(i+1)+0xc0,0)
for x,y,kind,mask,selected in groups:
    points=[(table[(x+i*4)%13],table[(y+i*3)%13]) for i in range(3)]
    load_index([load_unit(i+1,t,1024+points[i][0],1024+points[i][1],(11,11,11,11)) for i,t in enumerate([7,41,64])])
    write(item+0x64,kind);byte(item+0x4c,1)
    for i in range(3):write(unit(i+1)+0xdc,0 if mask&(1<<i) else 1)
    got=run(0x4e8280,region,[item],0x440930)
    if got!=(unit(selected) if selected else 0):raise RuntimeError((points,kind,mask,got,selected))
if len(groups)!=2704:raise RuntimeError(len(groups))
print("PASS",len(groups),"PC three-worker pickup contests")
