from spell import *
write(0x6d5bfc,0x760000)
w(0x57f1d4,64,2);w(0x57f1d6,64,2);write(0x6d1260,0x790000)
# A flat zero-elevation terrain map and no elevation restrictions.
for ptr in (0x5993a8,0x5993c4,0x6d5ec8,0x5993d0):write(ptr,0x780000)
byte(0x57eee8,2);write(0x512684,0);write(0x6509b0,0)
for k,v in enumerate([800,800,1200,1200,0]):write(0x58dc60+4*k,v)
def ping(u,pc,size,unused):
    global dest
    sp=rr(UC_X86_REG_ESP)
    dest=(1,read(sp+4),read(sp+8))
    assert read(sp+12)==17
    rw(UC_X86_REG_ESP,sp+16);rw(UC_X86_REG_EIP,read(sp))
uc.hook_add(UC_HOOK_CODE,ping,begin=0x4a34c0,end=0x4a34c0)
for line in sys.stdin:
    if not line[0].isdigit(): continue
    row=list(map(int,line.split()))
    j,m=row[:2];boxes=[]
    for i in range(1,3 if m>=3 else 2):
        x,y,o,s,f=row[2+(i-1)*5:2+i*5]
        u=unit(i);prep(u,j,0,f,x=x,y=y);byte(u+0x4d,o);byte(u+0x4e,s)
        byte(sprite+64*i+15,0);boxes.append(box(j,x,y))
    load_index(boxes)
    write(0x6bee64,0);write(0x6bee6c,0)
    rw(UC_X86_REG_EBX,0x720400);write(0x720400,1);w(0x720400+0x18,j,2)
    rw(UC_X86_REG_ESP,stack);dest=(0,0,0)
    try:uc.emu_start(0x4c794e,0x4c79a2,count=40000)
    except Exception:print(row,hex(rr(UC_X86_REG_EIP)),file=sys.stderr);raise
    assert rr(UC_X86_REG_EIP)==0x4c79a2
    choice=sum(i for i in range(1,len(boxes)+1) if r(sprite+64*i+15,1)==45)
    print(*row,choice,*dest)
