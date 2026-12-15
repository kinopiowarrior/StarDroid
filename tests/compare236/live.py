from spell import *
# Unit tech requirements come from the PC binary itself.
run(0x46d4c0,0)
write(0x6d11c8,1)
write(0x6d5bfc,0x760000);write(0x69a604+8,0x732000);w(0x57f1d4,64,2);w(0x57f1d6,64,2);write(0x6d1260,0x790000)
def init_tech(te,all_on):
    for k in range(44):
        on=int(all_on or te==k)
        byte((0x58ce24+48 if k<24 else 0x58f038+40)+k,on)
        byte((0x58cf44+48 if k<24 else 0x58f128+40)+k,on)
def select(uc,pc,size,unused):
    global picked
    if pc==0x4752b0:
        picked=(read(rr(UC_X86_REG_ESP)+4)&255,rr(UC_X86_REG_EAX))
    else:
        picked=(rr(UC_X86_REG_ECX)&255,0)
    uc.emu_stop()
for pc in [0x4752b0,0x475310]:uc.hook_add(UC_HOOK_CODE,select,begin=pc,end=pc)
last=None
def live(z,profiles,flag=0,seed=0):
    global picked,last
    i,o,j,m,dist,pair,sid,f,g,h,s,e,order,native,ntarg,te,all_on,ah,ash,dx,dy,tx,ty,ld,initShield=z
    if last!=(te,all_on):init_tech(te,all_on);last=(te,all_on)
    x,y=800,960
    prep(a,i,2,f,ah,x,y)
    write(a+0x60,ash);byte(a+0x4d,2);write(a+0x134,0x70f000)
    boxes=[box(i,x,y)]
    for k in range(1+pair):
        u=unit(2+k);prep(u,j,1,g,h,x+dx,y+dy+56*k)
        write(u+0x60,s);w(u+0xa2,e,2)
        byte(u+0x4d,order)
        if m in (6,8,9,14,15):write(u+0x5c,a)
        if sid:
            sub=unit(k+5);prep(sub,sid,1,1,x=x+dx,y=y+dy+56*k);write(u+0x70,sub);write(sub+0x70,u)
        boxes.append(box(j,x+dx,y+dy+56*k))
    support=o in (148,137,141,119,180)
    if support:
        u=unit(3)
        prep(u,j,2,g,h,x+96,y+64);write(u+0x60,initShield);w(u+0xa2,e,2)
        if m in (16,17,18,19):byte(u+{16:0x117,17:0x116,18:0x118,19:0x11a}[m],12)
        boxes.append(box(j,x+96,y+64))
    load_index(boxes)
    vals=[]
    for campaign,fast in profiles:
        picked=(0,0)
        for k in range(1,4):byte(unit(k)+0x92,0)
        byte(0x690100+0x4e8*2,campaign*32)
        write(0x6957a0,flag)  # Clear the shared scoring flag between independent trials.
        write(0x51ca14,seed);write(0x6bee64,0);write(0x6bee6c,0)
        write(stack,stop);write(stack+4,fast)
        rw(UC_X86_REG_ESP,stack);rw(UC_X86_REG_EAX,a)
        uc.emu_start(0x4a13c0,stop,count=100000)
        assert rr(UC_X86_REG_EIP) in (stop,0x4752b0,0x475310),hex(rr(UC_X86_REG_EIP))
        order_id,who=picked
        assert who in (0,a,t,unit(3)),(o,hex(who))
        vals.extend([order_id,{0:0,a:4,t:1,unit(3):3 if support else 2}[who]])
    return vals
profiles=[(0,0),(0,1),(1,0),(1,1)]
if __name__=='__main__':
 for l in sys.stdin:
    if not l.startswith('p '):continue
    z=list(map(int,l.split()[1:]))
    try:print(*z,*live(z,profiles))
    except Exception as err:print(z,hex(rr(UC_X86_REG_EIP)),file=sys.stderr);raise
