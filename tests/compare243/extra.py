from base import *
b=0x731000
byte(0x57f0b4,0)
byte(0x596875,0)
for row in sys.stdin:
 if row[:2]=='L ':
  _,m,p,sel,status,sd=row.split()
  m,p,sel,status=map(int,(m,p,sel,status))
  write(0x6509b0,p)
  for i,ctrl in enumerate([2,1,2,2,3,7,0,8,0,0,0,7]):
   byte(0x57eee8+36*i,2 if m>=4 and i<8 else ctrl)
   byte(0x57eeea+36*i,i%4+1)
   byte(0x58d700+i,int(m==1 and i==1))
   uc.mem_write(0x58d634+12*i,bytes([1+m%2 if i==j else (i+j)%3 if m&2 else 1+m%2 if (i+j)%3 else 0 for j in range(12)]))
  rw(UC_X86_REG_ECX,sel);rw(UC_X86_REG_EDX,status)
  run(0x4c58f0,0,(0,))
  print('L',m,p,sel,status,''.join(str(c)for c in uc.mem_read(0x58d634+12*p,12)))
 if row[:2]=='F ':
  m,i,j,flags,action,sd=map(int,row.split()[1:])
  prep(a,i,0,flags,x=960,y=960)
  expected=r(0x662098+i,1)
  if m==3 and i==103:expected=3
  elif m==2 and expected in (4,5):expected=1
  elif not expected and flags&2 and run(0x47b2e0,a):expected=2
  assert expected==action,(i,action,expected)
  write(b,0)
  byte(0x68c300,23)
  rw(UC_X86_REG_ECX,a);rw(UC_X86_REG_EDX,1056)
  value=run(read(0x5153fc+4*action),action,(960,b,j))&255
  assert read(b)==0 and r(0x68c300,1)==23
  print('F',m,i,j,flags,action,value)
