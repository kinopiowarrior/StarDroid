from base import *
b=0x731000
panel=0x732000
byte(0x57eee8,2)
byte(0x58d700,0)
write(0x6509b0,0)
banks=(0x581ed4,0x582024,0x581f04,0x582054,0x5822f4)
def panel_row(address):
    rw(UC_X86_REG_ECX,panel)
    rw(UC_X86_REG_EDX,0)
    run(address,0)
    return [read(panel+off) for off in (0x19c,0x1a0,0x1a4,0x24c)]
for row in sys.stdin:
    if not row.startswith('R '):continue
    m,kind,op,amount=map(int,row.split()[1:5])
    for bank,val in zip(banks,(160,280,300,450,0)):
        write(bank,val if m&1 else 0)
    uc.mem_write(b,struct.pack('<6IHBBI',1,0,0,0,0,amount,kind,27,op,0))
    rw(UC_X86_REG_ECX,b)
    assert run(read(0x512800+4*27),0)==1
    if m&2:
        for bank,val in zip(banks,(70,95,100,75)):
            write(bank,(read(bank)+val)&0xffffffff)
    units=panel_row(0x4b2b30)[3]
    buildings=panel_row(0x4b2af0)[3]
    overview=panel_row(0x4b2b70)
    assert overview[:2]==[units,buildings] and overview[3]==sum(overview[:3])&0xffffffff
    print('R',m,kind,op,amount,units,buildings)
