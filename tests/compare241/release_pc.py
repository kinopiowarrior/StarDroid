"""Exercise PC spell release eligibility only."""
from spell import *
run(0x46d4c0,0)
run(0x49e010,0)
write(0x6d11c8,1)
write(0x6d5bfc,0x760000);write(0x69a604+8,0x732000)
w(0x57f1d4,64,2);w(0x57f1d6,64,2);write(0x6d1260,0x790000)
orders=(113,115,119,120,121,122,137,141,142,143,144,145,146,147,148,180,181,182,184,185,186)
def scene(v,ai):
 boxes=[]
 byte(0x57eee8+2*36,1 if ai else 2)
 byte(0x57eee8+36,2)
 for n in range(len(v)//12):
    i,owner,x,y,flags,hp,sh,en,sid,heading,sf,shd=v[n*12:n*12+12]
    u=unit(n+1)
    prep(u,i,owner,flags,hp,x,y)
    write(u+0x60,sh);w(u+0xa2,en,2);byte(u+0x21,heading)
    if sid:
        sub=unit(6+n)
        prep(sub,sid,owner,sf,x=x,y=y)
        write(u+0x70,sub);write(sub+0x70,u)
        byte(sub+0x21,shd)
    boxes.append(box(i,x,y))
 write(a+0x134,0x70f000 if ai else 0)
 load_index(boxes)
def release(row):
 i,j,p,ai,mode=row[:5]
 scene(row[5:29],ai)
 if mode in range(1,8):byte(t+[0,0x117,0x119,0x121,0x11a,0x116,0x118,0x124][mode],4 if mode==3 else 20)
 write(a+0x5c,t);write(a+0x58,read(t+0x28))
 results=[]
 for o in orders:
    byte(a+0x4d,o)
    rw(UC_X86_REG_EDI,a)
    results.append(int(not run(0x492140,0)))
 print(*row[:5],*row[29:],*results)
for line in sys.stdin:
    if line.startswith('r '):release(list(map(int,line.split()[1:])))
