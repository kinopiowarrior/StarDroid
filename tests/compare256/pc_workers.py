"""Probe the PC mineral allocation filter after the common terrain test."""
from pathlib import Path
import os,sys,itertools
if len(sys.argv)!=3:raise SystemExit('pc_workers.py EXE TABLE_DIR')
os.environ['STARDROID_CHECK236']=sys.argv.pop()
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'compare236'))
from base import prep,unit,uc,run,w,r
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP, UC_X86_REG_EIP

worker,target=unit(1),unit(2)
def stub(value,drop=0):
    def skip(vm,address,size,unused):
        sp=vm.reg_read(UC_X86_REG_ESP)
        vm.reg_write(UC_X86_REG_EAX,value)
        vm.reg_write(UC_X86_REG_ESP,sp+4+drop)
        vm.reg_write(UC_X86_REG_EIP,r(sp))
    return skip
def mock(pc,v,n=0):
    return uc.hook_add(UC_HOOK_CODE,stub(v,n),None,pc,pc)
# Map reachability and order dispatch are outside the probe.
mock(0x442e80,1)
mock(0x4752b0,1,4)
def check():
    uc.reg_write(UC_X86_REG_ECX,target)
    uc.reg_write(UC_X86_REG_EDX,worker)
    return bool(run(0x443280,0))
cases=0
for kind in (7,41,64):
    prep(worker,kind,0,1)
    for controller,limited,busy,claimed in itertools.product((1,2),(0,1),(0,1),(0,1)):
        prep(target,176,11,1)
        w(0x57eee8,controller,1)
        w(0x695608,limited)
        w(target+0xd3,busy,1)
        w(target+0xd9,claimed,1)
        expect=not busy and not (controller==1 and limited and claimed)
        assert check()==expect,(kind,controller,limited,busy,claimed)
        cases+=1
    prep(target,176,11,1)
    w(worker+0xe0,0,1)
    uc.reg_write(UC_X86_REG_ECX,worker)
    run(0x433b90,target,(0,))
    assert r(target+0xd9,1)==1
    cases+=1
print('PASS',cases,'PC resource allocation checks')
