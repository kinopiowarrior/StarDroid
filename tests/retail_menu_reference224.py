"""Compare StarCraft 1.16.1 menu, score and music routines using a caller-owned PC executable."""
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
stack=0x7ff000
write(0x4fe0c4,clock_address)
now=1000
clock_step=0
cues=[]
fade_levels=[]

def resume(cleanup):
    sp=uc.reg_read(UC_X86_REG_ESP)
    uc.reg_write(UC_X86_REG_ESP,sp+4+cleanup)
    uc.reg_write(UC_X86_REG_EIP,read(sp))

def adapter(machine,address,size,unused):
    global now
    if address==clock_address:
        uc.reg_write(UC_X86_REG_EAX,now)
        now+=clock_step
        resume(0)
    elif address==0x4bbfd0: # Request to the pooled DirectSound device.
        cues.append(uc.reg_read(UC_X86_REG_EAX))
        resume(12)
    elif address==0x410268: # Set stream volume.
        sp=uc.reg_read(UC_X86_REG_ESP)
        value=struct.unpack('<i',uc.mem_read(sp+8,4))[0]
        fade_levels.append(value)
        resume(12)
    elif address in (0x4101d8,0x4100b8): # Stop and close the test stream.
        resume(4)
    elif address in (0x416000,0x4bbf50): # Cancel OS timer and stop score-fill slot.
        resume(0)
    elif address==0x4b36d3: # Isolate score arithmetic from text painting.
        uc.reg_write(UC_X86_REG_EIP,0x4b370b)
    elif address==0x4b374f:
        uc.reg_write(UC_X86_REG_EIP,0x4b3781)

uc.hook_add(UC_HOOK_CODE,adapter)

def invoke(address,argument=0):
    write(stack,stop)
    write(stack+4,argument)
    uc.reg_write(UC_X86_REG_ESP,stack)
    uc.emu_start(address,stop,count=150000)
    assert uc.reg_read(UC_X86_REG_EIP)==stop

write(0x6d59f4,1)
write(0x6cdfe4,25)
hover=[]
for now in (1000,1100,1199,1200):
    previous=len(cues)
    invoke(0x4dd1d0,0)
    if len(cues)>previous:
        hover.append(now)
assert hover==[1000,1200] and cues==[166,166]
invoke(0x4dd1d0,1)
assert cues[-1]==165
write(0x6cdfe4,0)
invoke(0x4dd1d0,1)
assert cues==[166,166,165]
write(0x6cdfe4,25)

write(0x59a0e0,1)
timings={}
for target in (0,4,1000):
    write(0x59a340,0)
    write(0x59a344,target)
    cues.clear()
    for tick in range(1,160):
        invoke(0x4b3670)
        if cues:
            break
    assert cues==[169]
    timings[str(target)]=tick*20
assert timings=={'0':20,'4':40,'1000':720}

write(0x6d5bac,1)
write(0x6d5bbc,1)
write(0x6d5bb4,-1204)
clock_step=1
invoke(0x4a5f50)
assert len(fade_levels)==33 and fade_levels[0]==-1209 and fade_levels[-1]==-10000
assert all(a>b for a,b in zip(fade_levels,fade_levels[1:]))
assert read(0x6d5bac)==0

result=dict(executableSha256=EXPECTED,scope='Original x86 routines with clock, display callbacks and sound device supplied by the fixture.',
            hoverMilliseconds=hover,enabledMenuCues=[166,166,165],mutedClickCues=[],
            scoreEndingMsByRawTarget=timings,briefingFadeCentibels=fade_levels)
if args.output:
    args.output.write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result))
