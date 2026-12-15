from base import *

def value(p,key):
    z=(p+3)*(key+7)*(m+19)
    return (0,z%4,z%127,0xffffffff if p==1 else z%128,z*2654435761 & 0xffffffff,
            0x80000000 if p%2 else 0x7fffffff)[m%6]

def reset():
    for p,ctrl in enumerate([2,1,2,2,3,7,0,8]):
        if m//6==1:ctrl=2
        if m//6==3:ctrl=1 if p==1 else 2 if p==3 else 0
        byte(0x57eee8+36*p,ctrl)
        byte(0x58d700+p,p if m//6==2 and p in (1,2) else 0)
        for i,bank in enumerate((0x57f0f0,0x57f120,0x581ed4,0x582024,0x581f04,0x582054,0x5822f4)):
            write(bank+4*p,value(p,i))
        for k in (0,37,106,230,231,232):
            bank={230:0x581ea4,231:0x581ff4,232:0x582114}.get(k,0x5878a4+48*k)
            write(bank+4*p,value(p,k+7))
            bank={230:0x581e14,231:0x581f64,232:0x5820b4}.get(k,0x584de4+48*k)
            write(bank+4*p,value(p,k+14)%128)
    byte(0x685180,0)

last=None
for row in sys.stdin:
    if not row.startswith('B '):continue
    m,cpu,kind,k,goal=map(int,row.split()[1:6])
    if m!=last:reset();last=m
    byte(0x58d70c,kind)
    w(0x58d70e,k,2)
    write(0x58d710,goal)
    write(0x58d708,cpu)
    run(0x4538b0,0)
    cells=[]
    for j in range(8):
        p,v=struct.unpack('<iI',uc.mem_read(0x68c308+8*j,8))
        if p>=0:cells.extend([p,v])
    print('B',m,cpu,kind,k,goal,*cells)
