"""Compare cloak layers, death cleanup, standalone orders and warp frames.
The caller supplies the PC executable. Interceptions isolate movement,
combat decisions, effects, queueing, and presentation from the rest of the game.
"""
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
from unicorn.x86_const import UC_X86_REG_EDI,UC_X86_REG_ESI,UC_X86_REG_EBX
import sys
unit,sprite,image=0x720000,0x721000,0x722000
stack,stop=0x740000,0x730000
def b(a):return read(a)&255
def store(a,v):uc.mem_write(a,bytes([v&255]))
def hook(u,pc,size,ctx):
    sp=u.reg_read(UC_X86_REG_ESP)
    if pc==0x48ed50:
        sound.append((u.reg_read(UC_X86_REG_EBX),u.reg_read(UC_X86_REG_ESI),read(sp+4),read(sp+8)))
    if pc==0x499bb0:
        images.append((u.reg_read(UC_X86_REG_EAX),read(sp+4)&65535,read(sp+8)&255))
    if pc==0x4d8470:
        animations.append((u.reg_read(UC_X86_REG_ECX),read(sp+4)))
    if pc==0x475420:
        finished.append(u.reg_read(UC_X86_REG_EAX))
    u.reg_write(UC_X86_REG_EIP,read(sp))
    u.reg_write(UC_X86_REG_ESP,sp+4+{0x48ed50:8,0x499bb0:8,0x4d8470:4}.get(pc,0))
    u.reg_write(UC_X86_REG_EAX,1)
for pc in (0x48ed50,0x443390,0x499bb0,0x4d8470,0x475420):
    uc.hook_add(UC_HOOK_CODE,hook,begin=pc,end=pc)
def invoke(pc,end=stop):
    uc.reg_write(UC_X86_REG_ESP,stack)
    write(stack,stop)
    uc.reg_write(UC_X86_REG_EDI,unit)
    uc.reg_write(UC_X86_REG_EAX,unit)
    uc.reg_write(UC_X86_REG_EBX,274 if pc==0x49b440 else 0)
    uc.reg_write(UC_X86_REG_ECX,image if pc in (0x4d5d10,0x4d5d70,0x4d8590) else 273)
    try:uc.emu_start(pc,end,count=1000)
    except Exception:
        print("PC error",hex(uc.reg_read(UC_X86_REG_EIP)))
        raise
    if uc.reg_read(UC_X86_REG_EIP)!=end:raise RuntimeError(hex(uc.reg_read(UC_X86_REG_EIP)))
def state(kind=1,base=0,always=0,hidden=0,flags=0):
    global sound,images,animations,finished
    sound,images,animations,finished=[],[],[],[]
    uc.mem_write(unit,bytes(0x200));uc.mem_write(sprite,bytes(0x100));uc.mem_write(image,bytes(0x100))
    write(unit+12,sprite);write(unit+0x64,kind);write(unit+0xdc,flags)
    write(sprite+0x1c,image);write(sprite+0x20,image)
    write(0x6d11fc,unit);write(0x6cefb5,1)
    store(0x667718,always)
    store(image+10,base);store(image+12,hidden*64)
    write(image+0x3c,sprite)
def read_state():
    return (b(image+10),(b(image+12)>>6)&1,b(image+0x30),b(image+0x31),(read(unit+0xdc)&0x300)>>8,b(unit+0x91),[n[0] for n in sound])
def check(ok,info):
    if not ok:raise RuntimeError(info)
notices=[]
queued=[]
buried=[]
extra=[]
fx=warp=order=death=0
for line in sys.stdin:
    fields=line.split()
    if not fields:continue
    if fields[0] in ("INACTIVE","ESCORT","CHASE","HANDOFF","HANGAR"):extra.append((fields[0],list(map(int,fields[1:]))))
    if fields[0] in ("SUSPEND","ATTACKER"):queued.append((fields[0],list(map(int,fields[1:]))))
    if fields[0] in ("POOL","FINISH"):notices.append((fields[0],list(map(int,fields[1:]))))
    if fields[0]=='UNBURROW':buried.append((int(fields[1]),fields[2]))
    if fields[0]=="DAT":
        t,flags=map(int,fields[1:])
        write(0x664080+4*t,flags)
    if fields[0]=="FX":
        action,m,always,hidden,clip=map(int,fields[1:6])
        state(base=m,hidden=hidden,always=always,flags=0x300 if action else 0)
        invoke(0x49b440 if action else 0x49b5b0)
        check(sound==[(clip,unit,1,0)],(fields[:6],sound))
        for i,host in enumerate(fields[6:]):
            if i:
                store(image+12,b(image+12)&254)
                mm=b(image+10)
                if mm in (2,5):invoke(0x4d5d70)
                elif mm in (4,7):invoke(0x4d5d10)
            actual=(*read_state()[:6],b(image+12)&1)
            check(actual==tuple(map(int,host.split(","))),(fields[:6],i,actual,host))
            fx+=1
    if fields[0]=="WARPFX":
        state(base=17)
        store(image+0x30,int(fields[1]));store(image+0x31,2);store(image+0x16,1)
        write(0x6d11f4,unit);store(unit+0x4f,4)
        for i,host in enumerate(fields[2:]):
            store(image+12,b(image+12)&254)
            invoke(0x4d8590)
            actual=(b(image+0x30),b(image+0x31),b(image+12)&1,b(unit+0x4f))
            check(actual==tuple(map(int,host.split(","))),(fields[:2],i,actual,host))
            warp+=1
    if fields[0]=="ORDER":
        t,stage,signal,left,new,done,cloaked=map(int,fields[1:])
        state(t);direction=(t*11+stage*3)&255
        store(unit+0x4d,174);store(unit+0x4e,stage);store(unit+0x4f,signal);store(unit+0x21,direction)
        write(0x666160,72)
        invoke(0x4ec4d0)
        check(finished==([unit] if done else []) and int(bool(read(unit+0xdc)&256))==cloaked,(line,finished,read_state()))
        if not done:
            check((left,new)==(b(unit+0x4f),b(unit+0x4e)),(line,b(unit+0x4f),b(unit+0x4e)))
        first=stage==0 and signal&1
        check(images==([(sprite,72,direction)] if first else []) and animations==([(image,21)] if first else []),(line,images,animations))
        order+=1
    if fields[0]=="DEATH":
        t,variant,flags,heard=map(int,fields[1:])
        state(t,base=3,flags=(0x310 if variant==2 else 0 if variant==1 else 0x300))
        invoke(0x4a07dc,0x4a0810)
        check((read(unit+0xdc)>>8)&3==flags and sound==([(274,unit,1,0)] if heard else []),(line,read_state()))
        death+=1
check((fx,warp,order,death)==(5904,162,2736,15),(fx,warp,order,death))
print("PASS",fx,"cloak frames,",warp,"warp frames,",order,"scripted orders,",death,"death effects")
# Enter the original queue activator. Stop at the first insertion or
# ordinary activation path, before either mutates the queue.
def observed(u,pc,size,ctx):
    u.emu_stop()
queue_hooks=[uc.hook_add(UC_HOOK_CODE,observed,begin=address,end=address) for address in (0x475055,0x47508a)]
q=0x729000
state(flags=0x1010)
write(unit+0x134,0x726000);write(unit+0x74,q)
total=inserted=0
for t,row in buried:
    write(unit+0x64,t)
    for cmd,expected in enumerate(row):
        store(q+8,cmd)
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.reg_write(UC_X86_REG_ECX,unit)
        uc.emu_start(0x475000,stop,count=80)
        pc=uc.reg_read(UC_X86_REG_EIP)
        check(pc==(0x475055 if expected=="1" else 0x47508a),(hex(pc),t,cmd,expected))
        inserted+=int(expected);total+=1
check(total==228*189,total)
print("PASS",total,"PC underground order decisions,",inserted,"insertion branches")

# Compare the ordinary visible dispatch table with intact timers. Isolate the
# first movement request and subsequent fighter dispatch in order 55.
def route(u,pc,size,ctx):
    sp=u.reg_read(UC_X86_REG_ESP)
    result=1
    if pc==0x4eb820:
        moves.append((u.reg_read(UC_X86_REG_ESI),u.reg_read(UC_X86_REG_EBX),u.reg_read(UC_X86_REG_EDI)))
        result=accepted
    elif pc in (0x4665d0,0x4666a0):
        calls.append((pc,u.reg_read(UC_X86_REG_EDI)))
    elif pc==0x475310:
        handoffs.append((u.reg_read(UC_X86_REG_ESI),u.reg_read(UC_X86_REG_ECX)&255))
    u.reg_write(UC_X86_REG_EIP,read(sp))
    u.reg_write(UC_X86_REG_ESP,sp+4)
    u.reg_write(UC_X86_REG_EAX,result)
for addr in (0x43ff90,0x4eb820,0x4665d0,0x4666a0,0x475310):
    uc.hook_add(UC_HOOK_CODE,route,begin=addr,end=addr)
for addr in (0x465b3e,0x465b5a):
    uc.hook_add(UC_HOOK_CODE,observed,begin=addr,end=addr)

def retire(u,pc,size,ctx):
    child=u.reg_read(UC_X86_REG_EAX)
    check(not read(child+0xc0),("retired while attached",child))
    retiring.append(child)
    sp=u.reg_read(UC_X86_REG_ESP)
    u.reg_write(UC_X86_REG_EIP,read(sp));u.reg_write(UC_X86_REG_ESP,sp+4)
uc.hook_add(UC_HOOK_CODE,retire,begin=0x475710,end=0x475710)
totals=dict(INACTIVE=0,ESCORT=0,CHASE=0,HANDOFF=0,HANGAR=0)
for tag,args in extra:
    totals[tag]+=1
    moves=[];calls=[];handoffs=[];accepted=1
    if tag=="INACTIVE":
        cmd,timer,new,stage,left=args
        state(0,flags=0x20000)
        store(unit+0x4d,cmd);store(unit+0x4e,2);store(unit+0x85,timer)
        invoke(0x4ec4d0)
        actual=tuple(b(unit+offset) for offset in (0x4d,0x4e,0x85))
        check((new,stage,left)==actual,(tag,args,actual))
    elif tag=="ESCORT":
        kind,initial,same,target,x,y,order,stage,waypoint=args
        state(kind)
        store(unit+0x4d,55);store(unit+0x4e,initial)
        write(unit+0x58,x+(y<<16));write(unit+0x5c,0x726000 if target else 0)
        write(unit+0x10,x+(y<<16) if same else 0)
        invoke(0x466720)
        check(moves==([(unit,x,y)] if not initial else []),(tag,args,moves))
        check(calls==[(0x4665d0 if kind in (81,83) else 0x4666a0,unit)],(tag,args,calls))
        actual=b(unit+0x4d),b(unit+0x4e),int(read(unit+0x1c)==x+(y<<16))
        check(actual==(order,stage,waypoint),(tag,args,actual))
        if not initial:
            accepted=0;calls.clear();moves.clear()
            store(unit+0x4d,55);store(unit+0x4e,0);write(unit+0x1c,0)
            invoke(0x466720)
            check(not calls and b(unit+0x4e)==0 and read(unit+0x1c)==x+(y<<16),("diverted",args,calls))
    elif tag=="CHASE":
        kind,ai,hold,ready,force,chase=args
        state(kind,flags=0x8000000*ready+8*force)
        store(unit+0x4c,1);store(0x57eee8+36,1 if ai else 2)
        write(stack+12,0);write(stack-4,hold)
        uc.reg_write(UC_X86_REG_EBP,stack);uc.reg_write(UC_X86_REG_ESI,unit)
        uc.emu_start(0x465b0c,stop,count=50)
        pc=uc.reg_read(UC_X86_REG_EIP)
        check(pc==(0x465b3e if chase else 0x465b5a),(tag,args,hex(pc)))
    elif tag=="HANDOFF":
        kind,ai,timer,hold,expected=args
        state(kind)
        write(unit+0x134,0x726000 if ai else 0);store(unit+0x54,timer)
        store(unit+0x4d,(61 if kind in (81,83) else 56)+hold)
        write(stack,0);write(stack+4,stop)
        uc.reg_write(UC_X86_REG_ESP,stack);uc.reg_write(UC_X86_REG_EAX,0);uc.reg_write(UC_X86_REG_EDI,unit)
        uc.emu_start(0x4665ea if kind in (81,83) else 0x4666b8,stop,count=50)
        check(uc.reg_read(UC_X86_REG_EIP)==stop and handoffs==([(unit,156)] if expected else []),(tag,args,handoffs))
    elif tag=="HANGAR":
        kind,out,seed,stored,visible,after,*timers=args
        state(kind);retiring=[]
        write(0x6d11c8,1);write(0x51ca14,seed)
        slots=[0x726000+i*0x200 for i in range(4)]
        for n,children in enumerate((slots[out:],slots[:out])):
            write(unit+0xc0+n*4,children[0] if children else 0)
            store(unit+0xc8+n,len(children))
            for i,child in enumerate(children):
                uc.mem_write(child,bytes(0x180))
                write(child+0x64,73 if kind in (72,82) else 85);write(child+0xc0,unit)
                write(child+0xc4,children[i+1] if i+1<len(children) else 0)
                write(child+0xc8,children[i-1] if i else 0)
                write(child+0x110,4 if n and out==2 and i==0 else 0)
        uc.reg_write(UC_X86_REG_ESI,unit)
        invoke(0x466170)
        check(retiring==slots[out:] and (stored,visible,after)==(b(unit+0xc8),b(unit+0xc9),read(0x51ca14)),(tag,args,retiring))
        check(not read(unit+0xc0) and not read(unit+0xc4) and all(not read(ch+0xc0) for ch in slots),(tag,args))
        check(timers==[read(ch+0x110)&65535 for ch in slots[:out]],(tag,args,timers,[read(ch+0x110) for ch in slots[:out]]))
check(list(totals.values())==[138,48,64,48,12],totals)
print("PASS PC dispatch, escort movement, pursuit, handoffs and hangar cleanup",totals)

# Exercise queue insertion, removal and activation with a small real order
# free list. Skip only the animation change at the end of activation.
for h in queue_hooks:uc.hook_del(h)
uc.hook_add(UC_HOOK_CODE,hook,begin=0x497880,end=0x497880)
attacker=0x725000
write(attacker+12,0x725200);write(0x725214,100+(150<<16))
pending=0x727000
def free_orders():
    uc.mem_write(pending,bytes(0x180))
    write(0x64b2e0,pending+32);write(0x64b2e4,pending+64)
    write(pending+36,pending+64);write(pending+64,pending+32)
    write(0x641698,1)
def start_queue(pc):
    uc.reg_write(UC_X86_REG_ESP,stack)
    write(stack,stop)
    uc.emu_start(pc,stop,count=1800)
    check(uc.reg_read(UC_X86_REG_EIP)==stop,(hex(pc),hex(uc.reg_read(UC_X86_REG_EIP))))
kept=stashed=0
for tag,record in queued:
    if tag=="ATTACKER":
        kind,ai,aimed,cmd,expected=record
        state(kind);free_orders()
        write(unit+0x134,0x726000 if ai else 0);store(unit+0x4d,6)
        write(unit+0x74,pending);write(unit+0x78,pending);write(unit+0x7c,attacker)
        store(pending+8,cmd);write(pending+10,228)
        write(pending+12,256+(384<<16));write(pending+16,attacker if aimed else 0)
        uc.reg_write(UC_X86_REG_ECX,unit)
        start_queue(0x475000)
        check(b(unit+0x4d)==cmd and read(unit+0x7c)==(attacker if expected else 0),(tag,record,read(unit+0x7c)))
        kept+=1
    elif tag=="SUSPEND":
        kind,tail,aimed,lock,anim,order=record
        state(kind,flags=lock*4096+anim*8192);free_orders()
        write(unit+0x134,0x726000);store(unit+0x4d,6)
        write(unit+0x58,222+(333<<16));write(unit+0x5c,attacker if aimed else 0)
        write(unit+0x50,228 if aimed else 0)
        if tail:
            write(unit+0x74,pending);write(unit+0x78,pending);store(pending+8,1)
            write(pending+12,410+(215<<16))
        write(stack+4,276+(450<<16));write(stack+8,0);write(stack+12,0)
        uc.reg_write(UC_X86_REG_EDX,unit);uc.reg_write(UC_X86_REG_ECX,109);uc.reg_write(UC_X86_REG_EAX,0)
        start_queue(0x474810)
        first=read(unit+0x74)
        check(b(unit+0x4d)==order,(tag,record,b(unit+0x4d)))
        if anim:
            check(b(first+8)==109 and read(first+12)==276+(450<<16) and read(first+10)&65535==228,(tag,record,first))
            first=read(first+4)
        else:check(read(unit+0x58)==276+(450<<16) and read(unit+0x50)&65535==228,(tag,record))
        check(b(first+8)==6 and read(first+12)==222+(333<<16) and read(first+16)==(attacker if aimed else 0),(tag,record,first))
        check(read(first+10)&65535==(228 if aimed else 0) and read(first+4)==(pending if tail else 0),(tag,record))
        stashed+=1
check(kept==3008 and stashed==64,(kept,stashed))
print("PASS",kept,"PC retaliation states and",stashed,"suspended orders")

# Run the SCV completion and failed add-on allocation paths, isolating the
# presentation calls and the failed unit allocator.
def notify(u,pc,size,ctx):
    sp=u.reg_read(UC_X86_REG_ESP)
    if pc==0x48ccb0:messages.append(u.reg_read(UC_X86_REG_EAX))
    if pc==0x4752b0:assigned.append(read(sp+4))
    if pc==0x45efe0:shown.append((u.reg_read(UC_X86_REG_EAX),read(sp+8)))
    if pc==0x4a09d0:
        check(u.reg_read(UC_X86_REG_ECX)==addon,"wrong add-on type")
        write(0x59cca0,61)
    u.reg_write(UC_X86_REG_EAX,0)
    u.reg_write(UC_X86_REG_EIP,read(sp))
    u.reg_write(UC_X86_REG_ESP,sp+4+{0x4752b0:4,0x45efe0:8,0x4a09d0:8}.get(pc,0))
for pc in (0x48ccb0,0x4752b0,0x45efe0,0x4a09d0):
    uc.hook_add(UC_HOOK_CODE,notify,begin=pc,end=pc)
for tag,record in notices:
    messages=[];assigned=[];shown=[];handoffs=[]
    if tag=="FINISH":
        replay,owner,building,announce,harvest=record
        state(7);store(unit+0x4c,owner);store(unit+0x4d,33)
        if building>=0:
            write(unit+0x5c,attacker);write(attacker+0x64,building);write(attacker+0xdc,1)
            write(attacker+0x80,unit);store(attacker+0x4c,0)
        write(0x6d0f14,replay);write(0x512684,0);write(0x6cdfec,1);store(0x6637a0+7,2)
        invoke(0x467a70)
        check(sound==([(136,unit,1,99)] if announce else []) and shown==([(unit,136)] if announce else []),(tag,record,sound,shown))
        check(assigned==([79] if harvest else []) and (building<0 or not read(attacker+0x80)),(tag,record,assigned))
    else:
        addon,viewer,announced,remaining=record
        state(113);store(unit+0x4c,0);write(unit+0xc4,addon)
        write(0x512684,viewer);write(0x51267c,0);write(0x512688,0)
        table=0x728000;write(0x6d1220,table);write(table,100);write(table+122,256)
        uc.reg_write(UC_X86_REG_EDI,unit)
        uc.reg_write(UC_X86_REG_EBP,stack+32)
        uc.reg_write(UC_X86_REG_ESP,stack+4)
        write(stack+36,stop)
        uc.emu_start(0x4e6b18,stop,count=200)
        check(uc.reg_read(UC_X86_REG_EIP)==stop and messages==([table+256] if announced else []) and (read(0x59cca0)&65535)==remaining,(tag,record,messages))
check(len(notices)==24,len(notices))
print("PASS",len(notices),"PC construction notices and add-on allocation failures")
