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
# Input: retail229 <archive directory> voices. Only the thread-local pointer
# is stubbed. Both rand() and the retail selection logic run unchanged.
stack,tls,stop=0x740000,0x730000,0x720000
def thread(u,pc,size,ctx):
    sp=u.reg_read(UC_X86_REG_ESP)
    u.reg_write(UC_X86_REG_EAX,tls)
    u.reg_write(UC_X86_REG_ESP,sp+4)
    u.reg_write(UC_X86_REG_EIP,read(sp))
uc.hook_add(UC_HOOK_CODE,thread,begin=0x4059e4,end=0x4059e4)
write(stack,stop)
rows=0
for line in sys.stdin:
    if len(line.split())!=6 or not line.split()[0].isdigit():continue
    lo,hi,previous,initial,actual,state=map(int,line.split())
    write(0x6d5be0,previous)
    write(tls+20,initial)
    uc.reg_write(UC_X86_REG_ESP,stack)
    uc.reg_write(UC_X86_REG_ESI,lo)
    uc.reg_write(UC_X86_REG_EDI,hi)
    uc.emu_start(0x48e940,stop,count=90)
    assert uc.reg_read(UC_X86_REG_EIP)==stop
    assert read(0x6d5be0)==actual==uc.reg_read(UC_X86_REG_EAX) and read(tls+20)==state, line
    rows+=1
assert rows>30000,rows
print("PASS",rows,"voice choices and random states")
