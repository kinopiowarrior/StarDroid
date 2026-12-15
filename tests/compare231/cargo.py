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
# Consume point-in-time fixture rows exported by retail231.cpp. The PC unit
# tables and code are supplied externally. Damage delivery, placement and
# order dispatch are stopped at their call sites.
stack, stop = 0x740000,0x730000
carrier,other,source,target = [0x59cb58 + 336*i for i in range(1,5)]
def short(addr,z):uc.mem_write(addr,struct.pack('<H',z&65535))
def byte(addr,z):uc.mem_write(addr,bytes([z&255]))
def at(addr):return uc.mem_read(addr,1)[0]
def init(u,t):
    uc.mem_write(u,bytes(336));short(u+0x64,t)
    write(u+0xc,0x720000+(u-carrier))
    write(read(u+0xc)+0x14,900|(900<<16))
    byte(u+0x4d,3);write(u+0xdc,1)
def call(pc,*params):
    write(stack,stop)
    for i,v in enumerate(params):write(stack+4+i*4,v)
    uc.reg_write(UC_X86_REG_ESP,stack)
    uc.emu_start(pc,stop,count=2600)
    assert uc.reg_read(UC_X86_REG_EIP)==stop,hex(uc.reg_read(UC_X86_REG_EIP))
    return uc.reg_read(UC_X86_REG_EAX)
def skip(ret=0):
    sp=uc.reg_read(UC_X86_REG_ESP)
    uc.reg_write(UC_X86_REG_ESP,sp+4+ret)
    uc.reg_write(UC_X86_REG_EIP,read(sp))
def hooks(cpu,pc,size,ctx):
    if pc==0x4eb820:
        hits.append('move');skip()
    elif pc==0x4bd0f0:
        cpu.reg_write(UC_X86_REG_EAX,0);skip()
    elif pc==0x438e70:
        cpu.reg_write(UC_X86_REG_EAX,1);skip(8)
    elif pc==0x474b40:
        assert cpu.reg_read(UC_X86_REG_EAX)&255==111
        hits.append('unload');skip()
    elif pc==0x475000:skip()
    elif pc==0x479930:
        assert cpu.reg_read(UC_X86_REG_EDI)==target and read(cpu.reg_read(UC_X86_REG_ESP)+4)==34
        hits.append(cpu.reg_read(UC_X86_REG_EAX))
        skip(20)
    elif pc==0x4e76c0:
        hits.append(cpu.reg_read(UC_X86_REG_ESI))
        write(read(cpu.reg_read(UC_X86_REG_ESP)+4),900|(900<<16))
        cpu.reg_write(UC_X86_REG_EAX,1)
        skip(4)
    elif pc in (0x4eb9f0,0x476550,0x475310,0x4e7e10):
        if pc==0x475310:hits.append(cpu.reg_read(UC_X86_REG_ECX))
        skip(4 if pc==0x4e7e10 else 0)
    elif pc in (0x475710,0x488af0):
        if pc==0x475710:hits.append(cpu.reg_read(UC_X86_REG_EAX))
        skip()
for addr in (0x4eb820,0x4bd0f0,0x438e70,0x474b40,0x475000,0x479930,0x4e76c0,0x4eb9f0,0x476550,0x475310,0x4e7e10,0x475710,0x488af0):
    h=uc.hook_add(UC_HOOK_CODE,hooks,begin=addr,end=addr)
    if addr==0x488af0:score_hook=h
init(source,0);init(carrier,11);init(other,0)
short(0x656ef4,250);byte(0x656fda,75)
counts=Counter()
for line in sys.stdin:
    if line[:2] not in ('T ','V ','S ','U ','X '):continue
    k,*row=line.split()
    row=list(map(int,row));counts[k]+=1
    hits=[]
    if k=='T':
        t,flags,*dims=row
        init(target,t)
        write(0x664080+4*t,flags)
        uc.mem_write(0x6617c8+8*t,struct.pack('<hhhh',*dims))
    if k=='V':
        flags,x,y,prior,now=row
        write(source+0xdc,1|(0x40 if flags&1 else 0))
        write(target+0xdc,1|(0x40 if flags&2 else 0)|(0x10 if flags&4 else 0))
        write(read(target+0xc)+0x14,(900+x)|((900+y)<<16))
        uc.reg_write(UC_X86_REG_ECX,target);uc.reg_write(UC_X86_REG_EDX,source)
        call(0x455530)
        assert hits==([250*256//75] if now else []),(t,row,hits)
        counts['prior_eligibility_misses']+=prior!=now
    if k=='S':
        limit,slot,life,first,left=row
        byte(0x660988+11,limit);byte(0x664410,1)
        uc.mem_write(carrier+0xb0,bytes(16));short(carrier+0xb0+2*slot,0 if life==5 else 2+2048*(life==1))
        init(other,0)
        if life in (2,3):byte(other+0x4d,0);byte(other+0x4e,int(life==3))
        if life==4:write(other+12,0)
        uc.reg_write(UC_X86_REG_EAX,carrier)
        assert call(0x4e6c90)==(other if first else 0),(row,'first')
        for needed in range(1,10):
            byte(0x664410+1,needed);short(source+0x64,1);write(source+0xdc,1)
            uc.reg_write(UC_X86_REG_EAX,carrier)
            assert call(0x4e6e00,source)==(left>=needed),(row,needed)
            counts['seat_checks']+=1
    if k=='U':
        kind,t,attached,idle,order,delay,spells,wait=row
        init(carrier,kind);init(other,t)
        write(carrier+0xdc,3 if kind==125 else 5)
        write(other+0x80,carrier);write(other+0x134,0x724000 if attached else 0)
        byte(0x664898+t,idle);byte(0x6636b8+t,130);byte(0x6616e0+t,130)
        uc.reg_write(UC_X86_REG_EAX,other)
        assert call(0x4e7f70)==1
        assert (hits[1:],at(carrier+0x54),at(other+0x57),at(other+0x54))==([order],delay,spells,wait),(row,hits)
        counts['prior_landing_misses']+=idle!=order
    if k=='X':
        workers,distance,unload,first,second=row
        init(carrier,69);init(other,65);init(source,83);init(target,64)
        write(0x664080+64*4,8)
        write(carrier+0x134,0x725000)
        write(carrier+0x2c,900*256);write(carrier+0x30,900*256)
        write(carrier+0x58,900+distance+(900<<16))
        short(carrier+0xb0,2);short(carrier+0xb2,3);short(carrier+0xb4,4*workers)
        call(0x4e7700,carrier)
        assert hits==['move']+[other]*first+[source]*second+['unload']*unload,(hits,row)
# Actual loop in the transport destruction branch. Verify all 8 slots are
# scanned and death order at either phase prevents a second kill.
for slot in range(8):
    for state in range(6):
        init(carrier,11);init(other,0)
        short(carrier+0xb0+2*slot,0 if state==5 else 2+2048*(state==1))
        if state in (2,3):byte(other+0x4d,0);byte(other+0x4e,int(state==3))
        if state==4:write(other+12,0)
        hits=[]
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.reg_write(UC_X86_REG_EBP,stack+256)
        uc.reg_write(UC_X86_REG_EBX,carrier)
        uc.emu_start(0x479823,0x47985e,count=500)
        assert uc.reg_read(UC_X86_REG_EIP)==0x47985e and hits==([other] if state==0 else [])
        counts['destruction']+=1
uc.hook_del(score_hook)
# A combat death on a hidden unit still runs the original score callback.
# Test the routine itself, including its multiplayer slot and lost-unit counters.
for hidden in (0,1):
    for loaded in (0,1):
        for hallucinated in (0,1):
            for t in (0,7,32,37,65):
                init(other,t)
                write(other+0xdc,1|(loaded<<6)|(hallucinated<<30))
                byte(read(other+12)+14,hidden<<5)
                byte(0x6637a0+t,8);write(0x664080+t*4,0)
                byte(0x57eee8+2*36,2);byte(0x58d700+2,0)
                indices=[0x58a364+t*48,0x5878a4+t*48+8,0x581e74,0x581ea4+8]
                for p in indices:write(p,0)
                uc.reg_write(UC_X86_REG_EDI,other);uc.reg_write(UC_X86_REG_EDX,2)
                call(0x488af0)
                assert [read(p) for p in indices]==[1-hallucinated]*len(indices)
                counts['combat_scores']+=1
assert counts['X']==16
assert (counts['T'],counts['V'],counts['S'],counts['U'])==(228,12768,432,64),counts
print('PASS',dict(counts))
