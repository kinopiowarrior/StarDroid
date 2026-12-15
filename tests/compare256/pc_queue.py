"""Compare PC heap order after admission with the same code Android uses."""
from pathlib import Path
import os,sys,random,subprocess
if len(sys.argv)!=4:raise SystemExit("pc_queue.py EXE TABLE_DIR HEAP_TEST")
probe=sys.argv.pop()
os.environ['STARDROID_CHECK236']=sys.argv.pop()
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'compare236'))
from base import uc,run,w,r
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_EDX
def pc(priorities):
    size,root=0x6900f8,0x68ff00
    w(size,0,1)
    for index,value in enumerate(priorities):
        # A generic slot skips the unrelated unit cap decision. Keep the
        # priority, identity, count, insertion and removal logic intact.
        uc.reg_write(UC_X86_REG_ECX,0)
        uc.reg_write(UC_X86_REG_EDX,0)
        run(0x447980,index,(value,0))
    order=[]
    while r(size,1):
        order.append(r(root+2,2))
        run(0x4476d0,0)
        assert len(order)<=63
    return order
rng=random.Random(256)
cases=[[50,50,80,80,80,90],[80]*63+[125],[10]*64,[50]*62+[80,20],[]]
for n in range(1,81):
    for choices in ([0,1,80,90,255],[50,80],range(256)):
        cases.append(rng.choices(choices,k=n))
lines=''.join(' '.join(map(str,[len(r),*r]))+'\n' for r in cases)
actual=subprocess.check_output([probe],input=lines,text=True).splitlines()
assert len(actual)==len(cases)
for case,raw in zip(cases,actual):
    expected=pc(case)
    observed=list(map(int,raw.split()))
    assert observed==expected,(case,expected,observed)
print('PASS',len(cases),'PC spending orders including equal priorities and overflow')
