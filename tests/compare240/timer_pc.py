"""PC AI clock, stopping before the unrelated town/economy updates."""
from base import *
def after_timers(uc,pc,size,obj):
    rw(UC_X86_REG_EIP,0x4489d0 if pc==0x44899f else stop)
for pc in (0x44899f,0x435bd0):uc.hook_add(UC_HOOK_CODE,after_timers,begin=pc,end=pc)
for elapsed in (0,4500):
    write(0x58d6f8,elapsed)
    write(0x59cc94,60)
    write(0x68fee4,0)
    for owner in range(8):
        byte(0x57eee8+owner*36,1)
        byte(0x690100+owner*0x4e8,2)
        byte(0x690115+owner*0x4e8,1)
    for n in range(1,401):
        run(0x4a2aad,0)
        mask=sum(r(0x690115+i*0x4e8,1)<<i for i in range(8))
        print('t',elapsed,n,read(0x59cc94),read(0x68fee4),mask)
