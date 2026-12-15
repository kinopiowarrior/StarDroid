from base import *
tls=0x731000
def leave(n,out):
 sp=rr(UC_X86_REG_ESP);rw(UC_X86_REG_EAX,out);rw(UC_X86_REG_ESP,sp+4+n);rw(UC_X86_REG_EIP,read(sp))
def observe(uc,pc,size,k):
 global cue,face
 if pc==0x4059e4: leave(0,tls)
 elif pc==0x48ed50:
    sp=rr(UC_X86_REG_ESP)
    cue=rr(UC_X86_REG_EBX) if read(sp+4) and rr(UC_X86_REG_EBX) else -1
    leave(8,int(cue>0))
 elif pc==0x45efe0:
    face=1;leave(8,1)
for pc in (0x4059e4,0x48ed50,0x45efe0):uc.hook_add(UC_HOOK_CODE,observe,begin=pc,end=pc)
write(0x512684,0)
def attempt(i,order,count,mask):
 global cue,face
 prep(a,i,0,3 if i>=106 else 1)
 write(0x640874,a);write(0x640548,count);write(0x6d5be0,-1);write(tls+20,0x739ad25b)
 out=[]
 for off in ([1]*mask+[0]):
    write(0x6cdfec,(3 if i>=106 else 5) if off else 7);write(0x64087c,0)
    cue=-1;face=0
    if order:run(0x48f4d0,a)
    else:run(0x48f910,0,(a,))
    out.append((cue,face,read(0x640548),read(tls+20)))
 return out[-1]

import re
catalog={int(k):prefix.rstrip('/') for (k,prefix) in re.findall(r'\{(\d+),\d+,\d+,\w+,"([^"]+)"\}',Path('native-engine/web/campaign_catalog.h').read_text())}
raw=(root/'dat'/'mapdata.dat').read_bytes()
table=(root/'dat'/'mapdata.tbl').read_bytes()
indices={}
for k in range(len(raw)//4):
    ix=struct.unpack_from('<I',raw,k*4)[0]
    if not ix:continue
    q=struct.unpack_from('<H',table,ix*2)[0]
    path=table[q:].split(bytes([0]))[0].decode('latin1').lower().replace(chr(92),'/')
    indices[path]=k
for l in sys.stdin:
 if l.startswith('f '):
    z=list(map(int,l.split()[1:]))
    if z[0] in (4,6,18,24,26,31):continue
    print(*z,*attempt(*z[:4]))
 if l.startswith('a '):
    z=list(map(int,l.split()[1:]))
    mission,i=z[:2]
    w(0x57f244,indices[catalog[mission]],2)
    print('mission',*z,run(0x45e320,i)&65535)
