from spell import *
run(0x46d4c0,0)
write(0x6d11c8,1);write(0x6d5bfc,0x760000);write(0x69a604+8,0x732000)
w(0x57f1d4,64,2);w(0x57f1d6,64,2);write(0x6d1260,0x790000)
for pl in (2,3):
 byte(0x58d634+pl*12+1,0);byte(0x58d634+12+pl,0)
 for k in range(44):
    byte((0x58ce24+24*pl if k<24 else 0x58f038+20*pl)+k,1)
    byte((0x58cf44+24*pl if k<24 else 0x58f128+20*pl)+k,1)
gate=0x690115+2*0x4e8
write(0x6d1238,0x720e00)
def hook(u,pc,size,unused):
    global picked,aborted
    if pc in (0x4752b0,0x475310):
        dest=rr(UC_X86_REG_EAX)
        picked=(read(rr(UC_X86_REG_ESP)+4)&255,1 if dest==unit(4) else 2 if dest else 0) if pc==0x4752b0 else (rr(UC_X86_REG_ECX)&255,0)
    else:aborted=pc
    rw(UC_X86_REG_EIP,stop)
for pc in (0x4752b0,0x475310,0x4753a0,0x48ef30,0x48ccb0):uc.hook_add(UC_HOOK_CODE,hook,begin=pc,end=pc)
def trial(l):
    global aborted,picked
    i,j,order,mode,who,second,subject=l[:7]
    boxes=[]
    for n in range(2 if second==-1 else 4):
        tid,owner,x,y,flags,hp,sh,en,sid,heading,ir,blind,mae,lock=l[7+n*14:7+(n+1)*14]
        u=unit(n+1)
        prep(u,tid,owner,flags,hp,x,y)
        write(u+0x60,sh);w(u+0xa2,en,2);byte(u+0x21,heading)
        write(u+0x2c,x*256);write(u+0x30,y*256);write(u+0x10,x+(y<<16))
        byte(u+0x118,ir);byte(u+0x123,blind);byte(u+0x124,mae);byte(u+0x117,lock)
        if sid:
            sub=unit(n+6);prep(sub,sid,owner,1,x=x,y=y)
            write(u+0x70,sub);write(sub+0x70,u)
        boxes.append(box(tid,x,y))
    load_index(boxes)
    for p in (2,3):
        byte(0x57eee8+p*36,1 if who else 2);byte(0x690115+p*0x4e8,0);byte(0x690100+p*0x4e8,0)
    write(a+0x134,0x70f000 if who else 0)
    write(a+0x58,read(t+0x28));write(a+0x5c,t);byte(a+0x20,4);byte(a+0x4d,order);byte(a+0x4e,1)
    write(0x6957a0,0);write(0x51ca14,0)
    rw(UC_X86_REG_EDI,a)
    valid=int(not run(0x492140,0))
    aborted=0
    run(0x492850,a)
    launched=int(r(a+0x4e,1)==2)
    paid=200*256-r(a+0xa2,2)
    block=r(gate,1)
    slots=[]
    if second>=0:
        b=unit(3)
        byte(b+0x4d,2);write(b+0x134,0x70f020)
        write(0x6903bc+0x4e8*2,b if second==34 else 0)
        for expiry in (0,1):
            if expiry:
                rw(UC_X86_REG_EAX,2*0x4e8);uc.emu_start(0x44897b,0x44898d,count=12)
                assert rr(UC_X86_REG_EIP)==0x44898d and not r(gate,1)
            picked=(0,0);write(0x51ca14,0);run(0x4a13c0,b,(0,))
            slots.extend(picked)
    print(*l[:7],*l[-5:],valid,launched,paid,aborted,block,*slots)
for line in sys.stdin:
 if not line.startswith('l '):continue
 z=list(map(int,line.split()[1:]))
 try:trial(z)
 except Exception: print(z,hex(rr(UC_X86_REG_EIP)),file=sys.stderr);raise
