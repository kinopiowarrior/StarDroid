"""Pair the same dispatch tests against a local 1.16.1 interpreter in Unicorn."""
import csv,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'compare226'))
native,out=map(Path,sys.argv[2:4])
del sys.argv[2:]
from ai_ref import uc,read,write,UC_X86_REG_ESP,UC_X86_REG_EIP
thread,script,regions,stack,stop=0x735000,0x736000,0x750000,0x7ff000,0x7fc000
p=2
player=0x690100+p*0x4e8
def dispatch():
    write(stack,stop)
    uc.reg_write(UC_X86_REG_ESP,stack)
    try:
        uc.emu_start(0x45cbd0,stop,count=200000)
    except Exception:
        print('PC',hex(uc.reg_read(UC_X86_REG_EIP)))
        raise
    assert uc.reg_read(UC_X86_REG_EIP)==stop
    return read(thread+8)
def test(op,condition):
    uc.mem_write(thread,bytes(52))
    uc.mem_write(regions,bytes(0x34*3))
    uc.mem_write(player,bytes(0x4e8))
    write(0x68c100,thread);write(0x68c104,script)
    write(thread+8,4);write(thread+16,p)
    write(0x6d5bfc,0x731200);write(0x731200,3)
    write(0x69a604+4*p,regions)
    uc.mem_write(script,bytes([9,0,0,0,op,2,120,0,36]))
    if op==14:
        if condition==1:write(player+22,1)
        if condition>=2:
            write(player+6,2)
            write(regions+0x34+5,condition)
    if op==15 and condition:write(player,1)
    if op==71 and condition:write(player,0x400)
    if op in (18,53):write(regions+0x34+8,condition)
    if op==99:write(regions+0x34+5,condition)
    for n in range(64):
        pc=dispatch()
        if pc==8:return n
        assert pc==4,(op,condition,n,pc)
        # Starting with the second tick the blocking condition is gone.
        write(player,0x401);write(player+22,1)
        uc.mem_write(regions,bytes(0x34*3))
    raise ValueError((op,condition,'timeout'))
with native.open() as f, out.open('w',newline='') as result:
    writer=csv.writer(result,lineterminator='\n')
    writer.writerow(['opcode','condition','native_delay','pc_delay','match'])
    for row in csv.DictReader(f,delimiter='\t'):
        op,val,delay=map(int,row.values())
        pc=test(op,val)
        writer.writerow([op,val,delay,pc,int(delay==pc)])
        if delay!=pc:print(op,val,delay,pc)
