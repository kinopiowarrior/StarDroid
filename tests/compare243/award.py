from base import *
byte(0x57f0b4,0);byte(0x596875,0)
b=0x731000
for p in range(12):
 byte(0x57eee8+p*36,2 if p<3 else 0)
 byte(0x58d700+p,0)
def check(kind,owner,k,selector=0):
 write(0x6509b0,owner)
 uc.mem_write(b,struct.pack('<IIIHBBBBH',1,selector,1,k,10,kind,0,0,0))
 rw(UC_X86_REG_ECX,b)
 return run(read(0x515a98+kind*4),0)&255
for row in sys.stdin:
 if not row.startswith('K '):continue
 m,i,flags=map(int,row.split()[1:4])
 byte(0x57eee8,10 if m==3 else 11 if m==4 else 2)
 byte(0x58d700,int(m==2))
 victim=11 if m==7 else 1
 prep(a,i,victim,flags)
 for bank in (0x581e74,0x581ea4,0x581fc4,0x581ff4,0x5820e4,0x582114,0x581f04,0x582054,0x5878a4+48*i,0x58a364+48*i):uc.mem_write(bank,bytes(48))
 rw(UC_X86_REG_EDI,a)
 rw(UC_X86_REG_EDX,1 if m==5 else 0xffffffff if m==6 else 0)
 run(0x488af0,0)
 vals=[]
 for k in (i,229,230,231,232):
  for addr,o in ((0x4604a0,0),(0x460380,victim)):
   rw(UC_X86_REG_ECX,o);rw(UC_X86_REG_EDX,k)
   vals.append(run(addr,0,(0,)))
 vals.extend((read(0x581f04),read(0x582054)))
 w(0x58d70e,229,2);write(0x58d710,3);write(0x58d708,1)
 # Measure the display value with a visible row, then restore the actual
 # player status before evaluating conditions on the unchanged counters.
 ctrl=r(0x57eee8,1);victory=r(0x58d700,1)
 byte(0x57eee8,2);byte(0x58d700,0)
 for goal in (False,True):
  write(0x68c30c,0)
  if goal:run(0x453710,0,(0x4604a0,),229)
  else:run(0x453790,0,(),0x4604a0)
  vals.append(read(0x68c30c))
 byte(0x57eee8,ctrl);byte(0x58d700,victory)
 vals.extend((check(5,0,229),check(8,2,229),check(18,0,229),check(15,0,i,17),check(15,0,229,17)))
 vals.extend([read(0x581ff4),read(0x581fc4+4*victim),read(0x581ea4),read(0x581e74+4*victim)])
 print('K',m,i,flags,*vals)
