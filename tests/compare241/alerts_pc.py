"""1.16.1 attack warning requests, timer and list operations. No sound device required."""
from spell import *

def capture(machine,address,size,unused):
    global cue
    cue=rr(UC_X86_REG_EBX)
    rw(UC_X86_REG_EIP,stop)

uc.hook_add(UC_HOOK_CODE,capture,begin=0x48ed50,end=0x48ed50)
write(0x512684,0)
write(0x6cdfec,7)
byte(0x57f1e2,1)
write(0x6d0f14,0)
write(0x57f1d0,0)
def ticks(n):
    for k in range(n):run(0x48e980,0)
def hit():
    global cue
    cue=0
    run(0x48f230,0,(a,))
    assert cue in (0,121),cue
    return int(bool(cue))

for row in sys.stdin:
    i,boxid,phase,before,inside,after=map(int,row.split())
    for ptr in (0x628430,0x59cc9c,0x6283ec,0x628428,0x66ff74,0x640870):
        write(ptr,0)
    # Test both phases of the common alternating counter.
    write(0x6d63cc,1-phase)
    for u,tid,x in ((a,i,1450),(t,0,1344)):
        prep(u,tid,0,1,x=x,y=1310)
        run(0x49dca0,u)
        for off in (0x13c,0x140,0x144,0x148):write(u+off,-1)
        rw(UC_X86_REG_ESI,u)
        run(0x46a3a0,0)
    assert hit() and r(a+0x87,1)==r(t+0x87,1)==100
    ticks(before)
    # Use the two list operations from HideUnit at 00493D3E / 00493D43.
    # Unrelated transport pathfinding and animation are outside this test.
    if boxid>=-1:
        run(0x49dea0,a)
        run(0x49dce0,a)
        assert read(0x6283ec)==a and read(0x628430)==t
    if boxid==-2: byte(sprite+64+12,0)
    ticks(inside)
    if boxid>=-1:
        run(0x49de50,a)
        run(0x49dca0,a)
    ticks(after)
    print(i,boxid,phase,before,inside,after,int(bool(r(a+0x87,1))),int(bool(r(t+0x87,1))),read(0x640870),hit())
