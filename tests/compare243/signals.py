from base import *
b=0x731000
write(0x6509b0,0)
write(0x6d11c8,1)
def apply(kind,op,index=0,amount=0):
    uc.mem_write(b,struct.pack('<6IHBBI',1,0,0,amount,0,index,0,kind,op,0))
    rw(UC_X86_REG_ECX,b)
    assert run(read(0x512800+4*kind),0)==1
def test(kind,cmp,amount=0,index=0):
    uc.mem_write(b,struct.pack('<IIIHBBBBH',1,13,amount,0,cmp,kind,index,0,0))
    rw(UC_X86_REG_ECX,b)
    # Switch Set returns the full bit mask. The trigger tests it for nonzero.
    return int(run(read(0x515a98+4*kind),0)!=0)
for row in sys.stdin:
    if row.startswith('D '):
        start,op,amount=map(int,row.split()[1:4])
        write(0x58d6f4,start)
        apply(14,op,amount=amount)
        print('D',start,op,amount,read(0x58d6f4),*(test(1,cmp,amount)for cmp in (0,1,10)))
    elif row.startswith('V '):
        i,start,op,seed=map(int,row.split()[1:5])
        addr=0x58dc40+4*(i//32)
        mask=1<<(i%32)
        write(addr,mask*start)
        write(0x51ca14,seed)
        apply(13,op,index=i)
        assert read(addr)&~mask==0
        print('V',i,start,op,seed,int(bool(read(addr)&mask)),read(0x51ca14),test(11,2,index=i),test(11,3,index=i))
