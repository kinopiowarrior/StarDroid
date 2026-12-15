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
def w(p,v,n=4):uc.mem_write(p,int(v).to_bytes(n,'little'))
def b(p):return uc.mem_read(p,1)[0]
unit=0x59cca8;sprite=0x72b800;image=0x735000;stack=0x7ff000;end=0x7fc000
def go(pc,reg,value):
    w(stack,end);uc.reg_write(UC_X86_REG_ESP,stack)
    uc.reg_write(reg,value)
    uc.emu_start(pc,end,count=1500)
    assert uc.reg_read(UC_X86_REG_EIP)==end
types=[]
for i in range(228):
    w(unit+0x64,i,2);go(0x491a50,UC_X86_REG_EAX,unit)
    tech=uc.reg_read(UC_X86_REG_EAX)&255
    if tech!=44:types.append((i,tech))
assert types==[(1,10),(8,9),(16,10),(21,9),(51,10),(99,10),(100,10),(104,10)]
# Real image list walker, redraw and cloak flags. Images have no rectangle on screen.
total=0
for entry in [0x49b2b0,0x49b1e0]:
  for timer in (0,7,30):
    for index in range(2):
      for old in range(19):
        uc.mem_write(unit,bytes(336));uc.mem_write(sprite,bytes(40));uc.mem_write(image,bytes(64))
        w(unit+12,sprite);w(unit+0x64,1,2);w(unit+0xa6,23,1);w(unit+0xe4,0xffffffff);w(unit+0x91,timer,1)
        w(unit+0xdc,1 if entry==0x49b2b0 else 0x200811)
        w(sprite+0x1c,image);w(image+10,old,1);w(0x667718,index,1);w(0x63ff5c,0)
        go(entry,UC_X86_REG_EDI,unit)
        total+=1
        assert read(unit+0xdc)&0x300==0x300 and b(unit+0x96)==1
        assert read(unit+0xe4)==0x80000000 and b(unit+0xa6)==109
        assert b(unit+0x91)==(timer if entry==0x49b2b0 else 0)
        assert b(image+10)==(3 if old in [0,2,4] else old) and bool(b(image+12)&64)==(not index)
        if old in (0,2,4):assert b(image+12)&1
print('PASS 228 cloak technology lookups and',total,'creation and order layer cases')
