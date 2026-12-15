from spell import *
run(0x46d4c0,0)
write(0x6d11c8,1);write(0x6d5bfc,0x760000);write(0x69a604+8,0x732000)
w(0x57f1d4,64,2);w(0x57f1d6,64,2);write(0x6d1260,0x790000)
for pl in (2,3):
 byte(0x58d634+pl*12+1,0);byte(0x58d634+12+pl,0)
 for k in range(44):
    byte((0x58ce24+24*pl if k<24 else 0x58f038+20*pl)+k,1)
    byte((0x58cf44+24*pl if k<24 else 0x58f128+20*pl)+k,1)
def select(uc,pc,size,unused):
    global picked
    if pc==0x4752b0:
        assert rr(UC_X86_REG_ESI)==a
        who=rr(UC_X86_REG_EAX)
        picked=(read(rr(UC_X86_REG_ESP)+4)&255,pool[who] if who else 0)
    else:
        picked=(rr(UC_X86_REG_ECX)&255,0)
    rw(UC_X86_REG_EIP,stop)
for pc in (0x4752b0,0x475310):uc.hook_add(UC_HOOK_CODE,select,begin=pc,end=pc)
def trial(v,full=True):
    global picked,pool
    i,j,k,h,n,sd,sel=v[:7]
    entities=[v[q:q+11] for q in range(7,len(v),11)]
    pool={unit(2):1,unit(3):2 if k>=0 else 3,unit(4):3}
    boxes=[]
    for b,(tid,owner,x,y,hp,sh,en,f,order,sid,attack) in enumerate(entities,1):
        u=unit(b)
        prep(u,tid,owner,f,hp,x,y);write(u+0x60,sh);w(u+0xa2,en,2);byte(u+0x4d,order)
        if b==2:
            if n==34:byte(u+0x119,131)
            if n==35:byte(sprite+64*b+12,0)
            if n==36:write(u+0xe4,0)
        if sid:
            sub=unit(b+6);prep(sub,sid,owner,1,x=x,y=y)
            write(u+0x70,sub);write(sub+0x70,u)
        if attack:write(u+0x5c,unit(len(entities)))
        if b in ([2] if k<0 else [2,3]):
            if h==2:byte(u+0x11a,30)
            if h==8:byte(u+0x121,2)
        boxes.append(box(tid,x,y))
    write(a+0x134,0x70f000)
    write(0x6903bc+0x4e8*2,a if i==34 else 0)
    load_index(boxes)
    values=[]
    for seed,flag in ([(0,0),(0,1),(0x739ad25b,0),(0x739ad25b,1)] if full else [(0,0)]):
        byte(0x690100+0x4e8*2,32 if h in (5,10) else 0);byte(0x690115+0x4e8*2,0)
        write(0x6957a0,flag);write(0x51ca14,seed)
        picked=(0,0);run(0x4a13c0,a,(0,))
        values.extend(picked)
    return values
if __name__=='__main__':
 for line in sys.stdin:
    if not line.startswith('s '):continue
    z=list(map(int,line.split()[1:]))
    try:print(*z[:7],*trial(z,not os.environ.get("SHORT")))
    except Exception:print(z,hex(rr(UC_X86_REG_EIP)),file=sys.stderr);raise
