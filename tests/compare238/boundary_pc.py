from pathlib import Path
import os,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'compare236'))
from base import *
tls=0x731000
def leave(n,out):
 sp=rr(UC_X86_REG_ESP);rw(UC_X86_REG_EAX,out);rw(UC_X86_REG_ESP,sp+4+n);rw(UC_X86_REG_EIP,read(sp))
def observe(uc,pc,size,k):
 global cue,face
 if pc==0x4059e4:leave(0,tls)
 elif pc==0x48ed50:
    sp=rr(UC_X86_REG_ESP)
    cue=rr(UC_X86_REG_EBX) if read(sp+4) and rr(UC_X86_REG_EBX) else -1
    leave(8,int(cue>0))
 elif pc==0x45efe0:
    face=1;leave(8,1)
for pc in (0x4059e4,0x48ed50,0x45efe0):uc.hook_add(UC_HOOK_CODE,observe,begin=pc,end=pc)
write(0x512684,0)
for line in sys.stdin:
 if not line.startswith('s '):continue
 v=list(map(int,line.split()[1:]))
 i,mode,no,order,flags,status,lock,sta=v[:8]
 if not no:
    prep(a,i,0,status)
    write(0x640874,a);write(0x640548,0);write(0x6d5be0,-1);write(tls+20,0x739ad25b)
 write(a+0xdc,status)
 byte(a+0x117,lock);byte(a+0x119,sta)
 write(0x6cdfec,flags);write(0x64087c,0)
 cue=-1;face=0
 if order:run(0x48f4d0,a)
 else:run(0x48f910,0,(a,))
 prev=read(0x6d5be0)
 print(*v,cue,face,read(0x640548),read(tls+20),-1 if prev==4294967295 else prev)
