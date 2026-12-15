"""Run the 1.16.1 validators in memory with the same DAT tables as the host fixture."""
from base import *

# The loader in compare236 verifies the executable before mapping the original routines.
for func in (0x46d450,0x46d4c0,0x46d530,0x46d5a0,0x46e100):
    run(func,0)
for i in range(228):
    byte(0x57f27c+i,1)
for k in range(44):
    byte((0x58ce24 if k<24 else 0x58f038)+k,1)
for k in range(61):
    byte((0x58d088 if k<46 else 0x58f24a)+k,3)
for i in (0,1,2):
    byte(0x57eee8+36*i,2)
byte(0x57eee8+11*36,0)
write(0x512684,0)
write(0x6509b0,0)
ptr=0x731000

def counts(i,completed,present):
    write(0x584de4+48*i,completed)
    write(0x582324+48*i,present)

def config(census,tech,upgrade):
    for k in range(44):
        byte((0x58cf44 if k<24 else 0x58f128)+k,int(tech))
    for k in range(61):
        byte((0x58d2b0 if k<46 else 0x58f2fe)+k,int(upgrade))
    for k in range(228):
        counts(k,int(census),int(census))

def actor(i,flags):
    prep(a,i,0,flags,x=960,y=960)
    for n in range(5):
        w(a+0x98+n*2,228,2)
    byte(a+0xa6,23)
    if i>=106:
        byte(a+0xc8,44)
        byte(a+0xc9,61)

def orders(m,i,flags,current):
    actor(i,flags)
    byte(a+0x4d,current)
    if m==7: byte(a+0xc0,3)
    if m>=9: byte(a+{9:0x119,10:0x117,11:0x124}[m],6)
    # Only 1 means allowed. The PC distinguishes a missing requirement from a rejection.
    return ''.join('1' if run(0x46dc20,a,(0,),k)==1 else '0' for k in range(189))

def click(m,i,j,owner,cargo,timer,flags,hp,actor_flags,action):
    actor(i,actor_flags)
    prep(t,j,owner,flags,hp,1056,960)
    if timer: byte(t+{1:0x119,2:0x117,3:0x124}[timer],10)
    byte(a+0xe0,cargo)
    write(ptr,t)
    byte(0x68c300,23)
    expected_action=r(0x662098+i,1)
    if not expected_action and actor_flags&2 and run(0x47b2e0,a):
        expected_action=2
    assert expected_action==action,(i,action,expected_action)
    rw(UC_X86_REG_ECX,a)
    rw(UC_X86_REG_EDX,1056)
    value=run(read(0x5153fc+4*action),action,(960,ptr,228))&255
    assert read(ptr)==t and r(0x68c300,1)==23
    return str(value)

def production(i,kind,k,add,host,m,flags):
    actor(i,flags)
    attachment=115 if m==27 and add==120 else 120 if m==27 else add
    prep(t,attachment,0,2 if m in (11,13,16,24,28) else 3|(0x400 if m==18 else 0))
    if add and m not in (26,28): write(a+0xc0,t)
    if host and m!=19:
        prep(unit(3),host,0,3)
        write(unit(3)+0xc0,a)
        write(a+0x80,unit(3))
    if m==4: byte(a+0xc8,0)
    if m==5: byte(a+0xc9,0)
    if 6<=m<=9:
        for n in range(1 if m==6 else 4 if m==7 else 5):
            w(a+0x98+2*n,111 if m==9 else 0,2)
    if m in (11,12,15,28):
        byte(a+0xa6,37)
        if m!=15: write(a+0xec,t)
    if m in (13,14,24,25):
        byte(a+(0x4d if m>=24 else 0xa6),31)
        write(a+0x5c,t)
    if m==17: byte(t+0x4d,0)
    if m==20: byte(a+0x4d,33)
    if m in (21,22): write(a+0xd0,t)
    if m in (22,23): w(a+0x98,14,2)
    if m>=29:
        lab=118 if i==114 else 117
        prep(unit(4),lab,11 if m==31 else 0,2 if m==30 else 3)
        if m==29: byte(unit(4)+0x4d,0)
        counts(lab,int(m==29),int(m!=31))
    rw(UC_X86_REG_EDI,0)
    rw(UC_X86_REG_ESI,a)
    if kind==3:
        value=run(0x46e1c0,k,(0,))
    else:
        value=run(0x46de90 if kind==1 else 0x46dfc0,0,(a,),k)
    if m>=29: counts(lab,1,1)
    return str(int(value==1))

prev=None
for line in sys.stdin:
    tag,*fields,observed=line.split()
    data=list(map(int,fields))
    key=(tag,data[0] if tag=='O' else 0)
    if key!=prev:
        if tag=='O':
            m=data[0]
            config(m in (1,3,4),m!=1,m in (4,8))
        elif tag=='C':
            config(False,True,False)
        else:
            assert tag=='P'
            config(True,False,False)
            for k in (18,29,32):
                byte((0x58cf44 if k<24 else 0x58f128)+k,1)
        prev=key
    print({'O':orders,'C':click,'P':production}[tag](*data))
