from spell import *
write(0x6d5bfc,0x760000)
w(0x57f1d4,64,2);w(0x57f1d6,64,2);write(0x6d1260,0x790000)
# A flat zero-elevation terrain map and no elevation restrictions.
for ptr in (0x5993a8,0x5993c4,0x6d5ec8,0x5993d0):write(ptr,0x780000)
byte(0x57eee8,2);write(0x512684,0);write(0x6509b0,0)
for k,v in enumerate([800,800,1200,1200,0]):write(0x58dc60+4*k,v)
run(0x46e100,0)
for i in (73,85):byte(0x57f27c+i,1)
b=0x731000
def observe(machine,pc,size,unused):
    # Record the actual call before animation, ownership bookkeeping or
    # allocation. A failed allocation still consumes one requested attempt.
    sp=rr(UC_X86_REG_ESP)
    # Allow the PC doodad callback, checks and flag write to execute.
    # Stop at order allocation or notification, after the Die check.
    if pc in (0x4745f0,0x475000):
        if pc==0x4745f0:
            u=rr(UC_X86_REG_ESI)
            assert u in (a,t)
            selected.append(u)
    else:
        u=rr(UC_X86_REG_EDI if pc==0x4a09d0 else UC_X86_REG_EAX)
        assert u in (a,t)
        if pc!=0x4e6340:selected.append(u)
    rw(UC_X86_REG_ESP,sp+4+{0x47c9f0:4,0x4a09d0:8,0x4745f0:8}.get(pc,0))
    rw(UC_X86_REG_EAX,0)
    rw(UC_X86_REG_EIP,read(sp))
for pc in (0x475710,0x4e6340,0x47c9f0,0x4a09d0,0x4745f0,0x475000):
    uc.hook_add(UC_HOOK_CODE,observe,begin=pc,end=pc)
for line in sys.stdin:
    if not line.startswith('a '):continue
    action,i,stage,modifier,any_type,who,fa,fb=map(int,line.split()[1:9])
    write(0x66ff74,0)
    for u,flags,x in ((a,fa,910),(t,fb,1096)):
        prep(u,i,who,flags,0 if stage==3 and u==a else None,x=x,y=926)
        if u==a and stage:byte(u+0x4d,0)
        for idx in range(5):w(u+0x98+idx*2,228,2)
        if action==52:w(u+0xd0,1234,2)
        if u==a and stage==2:continue
        for off in (0x13c,0x140,0x144,0x148):write(u+off,-1)
        rw(UC_X86_REG_ESI,u)
        run(0x46a3a0,0)
    uc.mem_write(b,bytes(32))
    write(b,1);write(b+16,who);write(b+20,275 if action==52 else 1)
    w(b+24,229 if any_type else i,2);byte(b+26,action);byte(b+27,modifier)
    rw(UC_X86_REG_ECX,b)
    selected=[]
    assert run(read(0x512800+4*action),0)==1
    if action==42:
        for u,flag in ((a,fa),(t,fb)):
            if (read(u+0xdc)^flag)&0x400 and u not in selected:selected.append(u)
    if action==43:selected=[u for u,flag in ((a,fa),(t,fb)) if (read(u+0xdc)^flag)&0x4000000]
    if action==52:selected=[u for u in (a,t) if r(u+0xd0,2)==275]
    print(action,i,stage,modifier,any_type,selected.count(a),selected.count(t))
