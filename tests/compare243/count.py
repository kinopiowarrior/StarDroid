from base import *
b=0x731000
totals=[0x57f0f0,0x57f120,0x57f180,0x57f150]
score=[0x581ed4,0x582024,0x581f04,0x582054,0x5822f4]
death={230:0x581e74,231:0x581fc4,232:0x5820e4}
kill={230:0x581ea4,231:0x581ff4,232:0x582114}
match={4:0x4605c0,5:0x4604a0,14:0x460160,15:0x460380,21:0x45ffe0}
byte(0x57f0b4,0)
byte(0x596875,0)
def death_addr(k):return death.get(k,0x58a364+48*k)
def kill_addr(k):return kill.get(k,0x5878a4+48*k)
def load(m):
 global init,vs,xs
 vs=[0 if m==3 else (0x7ffffffe if p==0 else 1) if m==4 else int(p!=0) if m==5 else 1<<p for p in range(12)]
 xs=vs[:8]+[0]*4
 init=struct.pack('<12I',*xs)
 for p,ctrl in enumerate([2,1,2,2,3,7,0,8,0,0,0,7]):
  byte(0x57eee8+p*36,2 if m==1 and p<8 else ctrl)
  byte(0x57eeea+p*36,p%4+1)
  byte(0x58d700+p, p if m==2 and p in (1,2) else 0)
  for q in range(12):byte(0x58d634+p*12+q,2 if p==q else (p+q)%3)
 for addr in totals+score:uc.mem_write(addr,init)
 for k in (0,37,106,230,231,232):
  uc.mem_write(kill_addr(k),init)
  uc.mem_write(death_addr(k),struct.pack('<12I',*vs))
def counter(owner,selector,kind,k):
 if kind in match:
  rw(UC_X86_REG_ECX,selector);rw(UC_X86_REG_EDX,k)
  ans=run(match[kind],0,(0,))
  return ans&255 if kind==14 else ans
 z=kind in (8,18)
 uc.mem_write(b,struct.pack('<IIIHBBBBH',1,selector,0,k if z else 0,0,kind,0 if z else k,0,0))
 rw(UC_X86_REG_ECX,b)
 return run(read(0x515a98+kind*4),0)&255
def update(owner,selector,kind,k,op,amount):
 fields=totals if kind==26 else score if kind==27 else [death_addr(k)] if k!=229 else [death[230],death[231]]
 for addr in fields:uc.mem_write(addr,init if kind!=45 else struct.pack('<12I',*vs))
 uc.mem_write(b,struct.pack('<6IHBBI',1,0,0,0,selector,amount,k,kind,op,0))
 rw(UC_X86_REG_ECX,b)
 assert run(read(0x512800+4*kind),0)==1
 if kind==45 and k==229:
  assert all(uc.mem_read(addr,48)==struct.pack('<12I',*vs) for addr in fields)
  return vs
 values=[struct.unpack('<12I',uc.mem_read(addr,48))for addr in fields]
 return [val for p in zip(*values)for val in p]
mode=None
for row in sys.stdin:
 if row[:2] not in ('T ','A '):continue
 x=row.split()
 m,owner,selector,kind,k=map(int,x[1:6])
 if mode!=(m,x[0]):load(m);mode=(m,x[0])
 write(0x6509b0,owner)
 if x[0]=='T': print(*x[:6],counter(owner,selector,kind,k))
 else:print(*x[:8],*update(owner,selector,kind,k,*map(int,x[6:8])))
