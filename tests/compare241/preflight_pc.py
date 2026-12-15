"""Independent PC cast preflight. No energy, ownership or hit inference."""
from spell import *
run(0x46d4c0,0)
write(0x6d11c8,1);write(0x6d5bfc,0x760000);write(0x69a604+8,0x732000)
w(0x57f1d4,64,2);w(0x57f1d6,64,2);write(0x6d1260,0x790000)
byte(0x58d634+25,0);byte(0x58d634+14,0)
for line in sys.stdin:
 if not line.startswith('s '):continue
 v=list(map(int,line.split()[1:]))
 i,j,k,h,n,sd,target=v[:7]
 if n!=120:continue
 entities=[v[q:q+11]for q in range(7,len(v),11)]
 for who in (0,1):
    for pos in (1,2):
        for b,(tid,owner,x,y,hp,sh,en,f,order,sid,attack) in enumerate(entities,1):
            u=unit(b)
            prep(u,tid,owner,f,hp,x,y);write(u+0x60,sh);w(u+0xa2,en,2);byte(u+0x4d,order)
        byte(0x57eee8+72,1 if who else 2)
        write(a+0x134,0x70f000 if who else 0)
        dest=unit(pos+1)
        byte(a+0x4d,182);write(a+0x5c,dest);write(a+0x58,read(dest+0x28))
        rw(UC_X86_REG_EDI,a)
        result=run(0x492140,0)
        print(i,j,k,who,pos,result)

