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
from itertools import product
# Run the disabled-worker routine including unlink and reacquisition.
# Substitute only the order-queue backend and the transition to the next order.
worker,site,stack,stop=0x720000,0x721000,0x740000,0x730000
calls=[]
def order(u,pc,size,ctx):
    if pc==0x474400:
        assert u.reg_read(UC_X86_REG_EDX)&255==89
    if pc==0x474b40:
        assert u.reg_read(UC_X86_REG_EAX)&255==88
    if pc==0x474a70:
        assert u.reg_read(UC_X86_REG_EAX)==site
        assert (u.reg_read(UC_X86_REG_ECX)&255)==(83 if action==82 else 87)
        write(worker+0x74,1)
    calls.append(pc)
    sp=u.reg_read(UC_X86_REG_ESP)
    u.reg_write(UC_X86_REG_ESP,sp+4)
    u.reg_write(UC_X86_REG_EIP,read(sp))
for pc in (0x474400,0x474b40,0x474a70,0x475000):
    uc.hook_add(UC_HOOK_CODE,order,begin=pc,end=pc)
write(stack,stop)
n=accepted=0
for worker_type,site_type,flags,active,busy,action,state in product(
    (7,41,64),(176,177,178,110,149,157,0,None),range(16),range(2),range(2),(82,86,87),range(3)):
    calls.clear()
    uc.mem_write(worker,bytes(0x150))
    uc.mem_write(site,bytes(0x150))
    write(worker+0x64,worker_type)
    write(worker+0x4d,action|(state<<8))
    write(worker+0xce,active)
    write(worker+0xd0,site if site_type is not None else 0)
    write(site+0x64,site_type or 0)
    write(0x664080+4*(site_type or 0),0x2000 if site_type else 0)
    write(site+0xd3,busy)
    write(site+0xd4,worker)
    write(worker+0xdc,(flags&1)<<10)
    for i,off in enumerate((0x117,0x119,0x124)):
        uc.mem_write(worker+off,bytes([(flags>>(i+1))&1]))
    uc.reg_write(UC_X86_REG_ESP,stack)
    uc.reg_write(UC_X86_REG_ESI,worker)
    uc.emu_start(0x468db0,stop,count=190)
    assert uc.reg_read(UC_X86_REG_EIP)==stop
    expect=bool(site_type and not (flags or active or busy) and action in (82,86) and state==2)
    want=[0x474400]+([0x474b40] if action==86 else [])+[0x474a70,0x475000]
    assert calls==(want if expect else [])
    assert read(site+0xd4)==(0 if expect else worker)
    assert (read(worker+0xce)&255)==(1 if expect else active)
    assert (read(site+0xd3)&255)==(1 if expect else busy)
    n+=1
    accepted+=expect
print("PASS",n,"PC worker resume cases,",accepted,"accepted")
