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
from unicorn.x86_const import UC_X86_REG_EBX, UC_X86_REG_ESI
unit,stack,stop=0x720000,0x740000,0x730000
def callback(u,pc,size,context):
    sp=u.reg_read(UC_X86_REG_ESP)
    if pc==0x48ed50:
        played.append((u.reg_read(UC_X86_REG_EBX),u.reg_read(UC_X86_REG_ESI),read(sp+4),read(sp+8)))
        u.reg_write(UC_X86_REG_EAX,admitted)
    else:
        announced.append((read(sp+8),u.reg_read(UC_X86_REG_EAX),read(sp+4)))
    u.reg_write(UC_X86_REG_EIP,read(sp))
    u.reg_write(UC_X86_REG_ESP,sp+12)
for target in [0x48ed50,0x45efe0]:
    uc.hook_add(UC_HOOK_CODE,callback,begin=target,end=target)
write(stack,stop)
write(stack+4,0) # Disable the separate string table lookup, verified by the host fixture.
write(unit+0x4c,0)
write(unit+12,0x721000)
rows=checked=trained=0
from unicorn.x86_const import UC_X86_REG_EDI
gun,victim=0x722000,0x724000
def put_xy(obj,x,y):
    write(obj+0x1014,(x&65535)|((y&65535)<<16))
def run_pc(entry,ecx,eax):
    uc.reg_write(UC_X86_REG_ECX,ecx)
    uc.reg_write(UC_X86_REG_EAX,eax)
    uc.reg_write(UC_X86_REG_ESP,stack)
    uc.emu_start(entry,stop,count=800)
    if uc.reg_read(UC_X86_REG_EIP)!=stop:
        raise RuntimeError(hex(uc.reg_read(UC_X86_REG_EIP)))
    return uc.reg_read(UC_X86_REG_EAX)
for obj in (unit,gun,victim):
    write(obj+12,obj+0x1000)
    write(obj+0x3c,1024)
    write(obj+0x48,64)
    write(obj+0x24,0)
    write(obj+0x4c,0)
put_xy(unit,1400,1400)
put_xy(gun,1407,1405)
write(gun+0x70,unit)
write(victim+0x64,0)
write(0x58f440,1)
angles=ranges=previous=0
watch_beacon=False
def at_preview(u,pc,size,context):
    if watch_beacon:u.emu_stop()
uc.hook_add(UC_HOOK_CODE,at_preview,begin=0x48f7b0,end=0x48f7b0)
for line in sys.stdin:
    if line.startswith("TYPE "):
        t,flags,ground,air,l,top,r,b=map(int,line.split()[1:])
        write(0x664080+t*4,flags)
        uc.mem_write(0x6636b8+t,bytes([ground]))
        uc.mem_write(0x6616e0+t,bytes([air]))
        uc.mem_write(0x6617c8+t*8,struct.pack("<HHHH",l,top,r,b))
        continue
    if line.startswith("WEAPON "):
        w,limit,mn,mx=map(int,line.split()[1:])
        uc.mem_write(0x656990+w,bytes([limit]))
        write(0x656a18+4*w,mn)
        write(0x657470+4*w,mx)
        continue
    if line.startswith("ANGLE "):
        w,t,dx,dy,start,expected,heading=map(int,line.split()[1:])
        write(unit+0x64,t)
        write(unit+0x20,start<<8)
        write(stack+4,w)
        uc.reg_write(UC_X86_REG_ESI,unit)
        result=run_pc(0x475be0,1400+dx,1400+dy)
        after=(read(unit+0x20)>>8)&255
        if (result,after)!=(expected,heading):
            raise RuntimeError((line,result,after))
        angles+=1
        continue
    if line.startswith("RANGE "):
        t,sub,attached,air,mode,angle,gap,old,new=map(int,line.split()[1:])
        write(unit+0x64,t)
        write(unit+0xdc,16 if t==103 else 0)
        write(unit+0x70,gun if sub!=t else 0)
        write(gun+0x64,sub)
        write(victim+0xdc,4 if air else 0)
        write(victim+0x100c,int(mode!=7))
        put_xy(victim,1400+gap,1400)
        write(unit+0x20,0 if mode in (0,2) else 2)
        write(gun+0x20,2 if mode==2 else 0)
        write(victim+0x20,(angle<<24)|(2 if 3<=mode<=6 else 0))
        origin=gun if attached else unit
        write(stack+4,origin)
        inside=run_pc(0x476870,0,victim)
        write(stack+4,victim)
        beyond=run_pc(0x476430,0,origin)
        observed=inside+2*beyond
        if observed!=new:
            raise RuntimeError((line,inside,beyond))
        ranges+=1
        previous+=int(observed!=old)
        continue
    if line.startswith("READY "):
        t,ready,*native=map(int,line.split()[1:])
        write(unit+0x64,t)
        uc.mem_write(0x661fc0+t*2,struct.pack("<H",ready))
        for mode,host in enumerate(native):
            write(0x512684,int(mode==4))
            write(0x6d0f14,int(mode==3))
            write(0x64086c,int(mode==2))
            write(0x6cdfec,int(mode!=1))
            uc.reg_write(UC_X86_REG_ESP,stack)
            uc.reg_write(UC_X86_REG_EAX,unit)
            played,announced=[],[]
            admitted=int(mode!=1 and ready!=0)
            uc.emu_start(0x48f440,stop,count=500)
            if (uc.reg_read(UC_X86_REG_EIP)!=stop or
                played!=([(host,unit,int(mode!=1),99)] if host>=0 else []) or
                announced!=([(host,unit,1)] if host>=0 else [])):
                raise RuntimeError((t,mode,host,played,announced))
            trained+=1
        continue
    if not line.startswith("SITE "):continue
    t,flags,*sounds=map(int,line.split()[1:])
    write(unit+0x64,t)
    uc.mem_write(0x6637a0+t,bytes([flags&255]))
    rows+=1
    for entry,sound in zip([0x48f7b0,0x48f6c0,0x48f630,0x48f5a0],sounds):
        for admitted in (0,1):
            for other,replay in ((0,0),(1,0),(0,1)):
                write(0x512684,other)
                write(0x6d0f14,replay)
                uc.reg_write(UC_X86_REG_ESP,stack)
                uc.reg_write(UC_X86_REG_EAX,unit)
                played,announced=[],[]
                uc.emu_start(entry,stop,count=500)
                ok=not other and not replay
                if (uc.reg_read(UC_X86_REG_EIP)!=stop or
                    played!=([(sound,unit,1,99)] if ok else []) or
                    announced!=([(sound,unit,1)] if ok and admitted else [])):
                    raise RuntimeError((t,hex(entry),other,replay,admitted,sound,played,announced))
                checked+=1
if (rows,checked)!=(228,5472): raise ValueError("Missing native placement inputs")
print("PASS",checked,"PC construction and landing audio/notice decisions")
if trained!=530:raise ValueError("Missing native production inputs")
print("PASS",trained,"PC ready notification decisions")
if angles!=28820 or not ranges:raise ValueError((angles,ranges))
print("PASS",angles,"PC arcs and",ranges,"movement range pairs,",previous,"prior misses")

# Follow execution from the command handler to the placement announcement.
# Only the failed terrain result is supplied here. The engine test uses actual tiles.
def blocked(u,pc,size,ctx):
    sp=u.reg_read(UC_X86_REG_ESP)
    u.reg_write(UC_X86_REG_EAX,fail)
    u.reg_write(UC_X86_REG_EIP,read(sp))
    u.reg_write(UC_X86_REG_ESP,sp+40)
uc.hook_add(UC_HOOK_CODE,blocked,begin=0x473fb0,end=0x473fb0)
watch_beacon=True
for t in (197,198,199):
    write(unit+0x64,t)
    write(0x662860+t*4,64+64*65536)
    for fail,expected in [(3,853),(4,855),(7,861),(10,856)]:
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.reg_write(UC_X86_REG_EAX,unit)
        uc.emu_start(0x4e3fb0,stop,count=200)
        sp=uc.reg_read(UC_X86_REG_ESP)
        if uc.reg_read(UC_X86_REG_EIP)!=0x48f7b0 or uc.reg_read(UC_X86_REG_EAX)!=unit or read(sp+4)!=expected+1:
            raise RuntimeError((t,fail,read(sp+4)))
print("PASS 12 PC flag beacon rejection messages")
