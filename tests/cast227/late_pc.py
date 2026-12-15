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
    
def unit(p,i,owner,hp,flags,energy,stasis):
    uc.mem_write(p,bytes(336))
    sp=0x750000+p-a
    for off,n,v in [(0x4c,1,owner),(0x4d,1,3),(0x64,2,i),(8,4,hp),(0xdc,4,flags),(0xa2,2,energy*256),(0x119,1,stasis),(12,4,sp),(0x28,4,1230+1110*65536),(0xe4,4,0xffffffff)]:w(p+off,v,n)
    w(sp+0x14,1230+1110*65536);w(sp+0xc,255,1)


table=0x712000
w(0x6d1238,table);w(table,1800,2)
for j in range(1800):w(table+2+j*2,4000+j,2)
def hook(uc,addr,size,data):
    global status
    if addr==0x48ef30:status=rr(UC_X86_REG_EAX)-table-4000+1
    else:status=-1
    uc.emu_stop()
for address in (0x48ef30,0x49291a,0x4927a9):uc.hook_add(UC_HOOK_CODE,hook,None,address,address)
for order,caster,tech in [(115,1,1),(113,12,8),(120,45,18),(121,45,13),(143,9,7),(145,46,14),(180,34,24),(185,34,30),(141,9,6),(148,67,20),(182,63,27),(184,63,29)]:
    for kind in (228,0,1,8,106):
        if kind==228 and order in (182,184):continue
        if order==184 and kind!=1:continue
        for state in ('validity','invincible','stasis'):
            if kind==228 and state!='validity':continue
            unit(a,caster,0,units[caster][3],1,200,0)
            unit(t,kind if kind<228 else 0,1,100*256,1|(units.get(kind,[0,0])[1]&4)|(0x4000000 if state!='validity' else 0),50,20 if state=='stasis' else 0)
            w(a+0x4d,order,1);w(a+0x58,1230+1110*65536);w(a+0x5c,t if kind!=228 else 0)
            for i,val in enumerate([stop,tech,320,0x751000]):w(stack+4*i,val)
            rw(UC_X86_REG_ESP,stack);rw(UC_X86_REG_EBX,a)
            default={141:880,148:899,182:1326,184:1330}.get(order)
            rw(UC_X86_REG_EAX,default or a)
            status=None
            uc.emu_start(0x4926d0 if default else 0x492850, stop,count=1500)
            assert status is not None,(kind,state,hex(rr(UC_X86_REG_EIP)))
            print(order,caster,kind,state,status)
