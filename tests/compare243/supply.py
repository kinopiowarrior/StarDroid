from base import *
for row in sys.stdin:
    if not row.startswith('S '):continue
    m,i,owner,count,complete,score,flags,nxt=map(int,row.split()[1:9])
    prep(a,i,owner,flags)
    byte(a+0xa4,0)
    w(a+0x98,nxt,2)
    arrays=[0x582324+48*i,0x581de4,0x581f34,0x582084,0x584de4+48*i,0x581e14,0x581f64,0x5820b4,
            0x581e44,0x581f94,0x581ed4,0x582024,0x582174,0x582144,0x582204,0x5821d4,0x582294,0x582264]
    for addr,start in zip(arrays,[10]*10+[20000]*2+[100]*6):write(addr+4*owner,start)
    run(0x488bf0,a,(count&0xffffffff,))
    if complete:
        rw(UC_X86_REG_EDI,a)
        rw(UC_X86_REG_ECX,count & 0xffffffff)
        run(0x488d50,0,(score,))
    print('S',m,i,owner,count,complete,score,flags,nxt,*(read(addr+4*owner)for addr in arrays))
