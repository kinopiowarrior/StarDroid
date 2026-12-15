"""Run the PC campaign attack selector on every complete, exported decision state."""
import os,sys,csv,gzip,struct
from pathlib import Path
src,exe,tables,folder,case=[Path(x).resolve() for x in sys.argv[1:6]]
mode=sys.argv[6] if len(sys.argv)>6 else ''
sys.path[:0]=[str(src/'tests/compare236'),str(src/'tests/compare245')]
os.environ['STARDROID_CHECK236']=str(tables)
sys.argv=[sys.argv[0],str(exe)]
from base import uc,w,r,read,write,UC_X86_REG_ESP,UC_X86_REG_EIP
from terrain import Terrain,PATHS
uc.mem_map(0xa00000,0xc00000)
t=Terrain(str(folder/(case.name.split('-')[0]+'.map')))
t.install(uc,write,w)
th,code,stack,stop=0x1310000,0x1320000,0x13f0000,0x13f1000
reg=0x1200000
regcount=r(PATHS,2)
def pcbits(units,p,x,y,campaign,alliances,seed,wave,regions,clock):
 active=0;owned=[0]*12
 assert len(units)<=1700 and len(wave)<=63 and len(alliances)==12
 us=bytearray(len(units)*336);ss=bytearray(len(units)*64)
 def wr(buf,n,pos,val,fmt='I'):struct.pack_into('<'+fmt,buf,n+pos,val)
 for i,(listed,owner,orig,t,order,px,py,flags,detect) in reversed(list(enumerate(units))):
  j=336*i;k=64*i
  u=0x1400000+j;sp=0x1500000+k
  wr(us,j,12,sp);wr(ss,k,10,orig,'B');wr(ss,k,20,px+(py<<16))
  wr(us,j,0x4c,owner,'B');wr(us,j,0x4d,order,'B');wr(us,j,0x64,t,'H')
  wr(us,j,0xdc,flags);wr(us,j,0xe4,detect);wr(us,j,0x6c,owned[owner]);owned[owner]=u
  if listed:wr(us,j,4,active);active=u
 if mode not in ('bare','without'):
  # Each linked turret in these positions is a separate controlled unit.
  # First try exact matches, and never guess between overlapping candidates.
  pairs={3:4,5:6,17:18,23:24,25:26,30:31}
  index={}
  for i,(_,o,_,t,_,xx,yy,*tail) in enumerate(units):
   index.setdefault((o,t,xx,yy),[]).append(i)
  for i,(_,o,_,t,_,xx,yy,*tail) in enumerate(units):
   if t in pairs:
    matches=index.get((o,pairs[t],xx,yy),[])
    if len(matches)==1 and len(index[o,t,xx,yy])==1:
     j=matches[0]
     wr(us,336*i,0x70,0x1400000+336*j)
     wr(us,336*j,0x70,0x1400000+336*i)
 uc.mem_write(0x1400000,bytes(us));uc.mem_write(0x1500000,bytes(ss))
 write(0x628430,active)
 for i,head in enumerate(owned):write(0x6283f8+4*i,head)
 buf=bytearray(0x34*2500)
 for i in range(regcount):
  wr(buf,0x34*i,0,i,'H');wr(buf,0x34*i,4,p,'B')
 for i,state,flags in regions:
  assert 0<=i<regcount
  wr(buf,0x34*i,5,state,'B');wr(buf,0x34*i,8,flags,'H')
 uc.mem_write(reg,bytes(buf));write(0x69a604+4*p,reg)
 uc.mem_write(0x58d634+12*p,bytes(alliances))
 player=0x690100+p*0x4e8
 uc.mem_write(player,bytes(0x4e8))
 write(player,0x20 if campaign else 0)
 uc.mem_write(th,bytes(52));write(0x68c100,th);write(0x68c104,code)
 write(th+8,4);write(th+16,p);write(th+36,x);write(th+40,y)
 uc.mem_write(code,bytes([9,0,0,0,14,2,120,0,36]))
 write(0x6d11c8,1);write(0x51ca14,seed);write(0x58d6f8,clock//16)
 for i,n in enumerate(wave):w(player+24+i*2,n,2)
 write(stack,stop);uc.reg_write(UC_X86_REG_ESP,stack)
 uc.emu_start(0x45cbd0,stop,count=60_000_000)
 assert uc.reg_read(UC_X86_REG_EIP)==stop
 slot=r(player+6,2)-1
 assert slot<regcount and (read(th+8),read(th+12)) in [(4,30),(8,120)]
 return slot,(r(reg+0x34*slot+2,2) if slot>=0 else -1),read(0x51ca14),read(th+8)
def parse(f):
 for line in f:
  kind,*values=line.split()
  vals=list(map(int,values))
  if kind=='S':meta=vals;units=[];regs=[]
  elif kind=='W':wave=vals
  elif kind=='R':regs.append(vals)
  elif kind=='U':units.append(vals)
  elif kind=='E':yield meta,units,wave,regs
  else:raise ValueError(line)
with gzip.open(str(case)+'.routes.gz','rt')as f,open(str(case)+'.'+mode+'pc.csv','w')as out:
 writer=csv.writer(out,lineterminator='\n')
 writer.writerow('case index tick owner seed requested units regions native_stage pc_stage native_goal pc_goal native_rng pc_rng pc_next'.split())
 for k,(meta,units,wave,regs) in enumerate(parse(f)):
  clock,p,x,y,campaign,seed,stage,goal,after,*alliances=meta
  ps,pg,prng,pc=pcbits(units,p,x,y,campaign,alliances,seed,wave,regs,clock)
  writer.writerow([case.name,k,clock,p,seed,len(wave),len(units),len(regs),stage,ps,goal,pg,after,prng,pc])
