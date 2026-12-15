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
from itertools import product
stack,unit,sprite,stop=0x740000,0x720000,0x721000,0x730000
write(stack,stop)
write(unit+12,sprite)
rows=diff=0
for line in sys.stdin:
    fields=line.split()
    if not fields or fields[0]!="WALK": continue
    _,kind,left,top,right,bottom,width,height,sx,sy,seed,newx,newy,priorx,priory,newseed=fields
    kind=int(kind)
    write(unit+0x64,kind)
    write(sprite+0x14,int(sx)|(int(sy)<<16))
    uc.mem_write(0x6617c8+8*kind,struct.pack("<hhhh",*map(int,(left,top,right,bottom))))
    write(0x628450,int(width)); write(0x6284b4,int(height))
    write(0x6d11c8,1);write(0x51ca14,int(seed))
    uc.reg_write(UC_X86_REG_ESP,stack)
    uc.reg_write(UC_X86_REG_EAX,unit)
    uc.emu_start(0x47c210,0x47c28c,count=240)
    assert uc.reg_read(UC_X86_REG_EIP)==0x47c28c
    xy=struct.unpack("<hh",uc.mem_read(unit+0x58,4))
    assert xy==(int(newx),int(newy)) and int(newseed)==read(0x51ca14), (line,xy,read(0x51ca14))
    diff+=xy!=(int(priorx),int(priory))
    rows+=1
assert rows>=4096 and diff>0
# Invoke the two script actions up to their exact order handoff.
thread=0x751000
write(stack+8,thread);write(thread+0x10,2)
write(0x6283f8+8,unit)
write(unit+0x4d,2);write(unit+0xa3,250)
orders=0
for pc,kind,order in ((0x45c5aa,60,181),(0x45c5fd,71,137)):
    write(unit+0x64,kind)
    for a,b,c,d in product((256,705,800),(118,613,728),(106,391,800),(123,432,728)):
        uc.mem_write(thread+0x14,struct.pack("<iiii",a,b,c,d))
        uc.reg_write(UC_X86_REG_EBP,stack)
        uc.reg_write(UC_X86_REG_ESP,stack-0x80)
        uc.emu_start(pc,0x475260,count=100)
        assert uc.reg_read(UC_X86_REG_EIP)==0x475260
        sp=uc.reg_read(UC_X86_REG_ESP)
        assert (read(sp+4),read(sp+8),read(sp+12))==(order,a+int((c-a)/2),b+int((d-b)/2))
        orders+=1
# Original mutual-alliance region handoff including sentinel index 0.
write(0x6d5bfc,0x710000);write(0x710000,5)
for owner in range(8):
    region=0x700000+owner*0x200
    write(0x69a604+owner*4,region)
    for i in range(5):
        write(region+52*i,i)
        uc.mem_write(region+52*i+4,bytes([owner,1 if owner==2 and i!=3 else 8 if i==2 else 0]))
uc.mem_write(0x58d634,bytes(144))
for a,b in ((2,3),(3,2),(2,4),(5,2)):uc.mem_write(0x58d634+12*a+b,bytes([1]))
write(stack+4,2);uc.reg_write(UC_X86_REG_ESP,stack)
uc.emu_start(0x439f50,stop,count=9000)
assert uc.reg_read(UC_X86_REG_EIP)==stop
for owner in (3,4,5):
    values=[uc.mem_read(0x700000+owner*0x200+52*i+5,1)[0] for i in range(5)]
    assert values==([0,4,8,0,4] if owner==3 else [0,0,8,0,0]),values
print("PASS",rows,"wander destinations,",diff,"prior differences,",orders,"spell centers and allied help")
