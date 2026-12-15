"""Measure unfilled recruitment slots separately from readiness to leave."""
from pathlib import Path
import os,sys
if len(sys.argv)!=3:raise SystemExit('pc_recruits.py EXE TABLE_DIR')
os.environ['STARDROID_CHECK236']=sys.argv.pop()
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'compare236'))
from base import prep,unit,uc,run,w,r,region
def slots(demand,active,training,egg=False):
    # Four requested slots. A completed unit on another post is a potential
    # recruit. An existing trainee defers recruitment without enabling departure.
    team,buffer,roles=0x690100,0x727000,0x729000
    uc.mem_write(team,bytes(0x4e8))
    uc.mem_write(region,bytes(0x34))
    w(team,32)
    for i in range(4):w(team+24+2*i,demand+1,2)
    head=0
    for i in range(1,active+training+2):
        u=unit(i);role=roles+i*32
        complete=i>training
        prep(u,36 if egg and not complete else demand,0,int(complete))
        if egg and not complete:w(u+0x98,demand,2)
        w(u+0x6c,head);head=u
        w(u+0x134,role);w(role+8,4,1);w(role+12,u)
        w(role+16,region if i<=training+active else region+0x34)
    w(0x6283f8,head)
    def missing(ready):
        n=run(0x438050,0,(region,buffer,ready))
        return sum(r(buffer+4*i)<228 for i in range(n))
    return missing(0),missing(1)
count=0
for demand,egg in [(0,False),(37,True),(47,True),(38,True)]:
    for active in range(5):
        for training in range(5-active):
            a,b=slots(demand,active,training,egg)
            expected=max(0,4-active-(2 if demand in (37,47) else 1)*training)
            assert (a,b)==(expected,4-active),(demand,active,training,a,b,expected)
            count+=1
print(count,'PC recruitment and readiness cases passed')
from base import UC_X86_REG_ESI,UC_X86_REG_ECX
def eligible(kind,health,shields=0):
    u=unit(1)
    prep(u,kind,0,1)
    w(u+8,health*256)
    w(u+0x60,shields*256)
    w(u+0x134,region)
    w(region+8,1,1)
    uc.reg_write(UC_X86_REG_ESI,u)
    uc.reg_write(UC_X86_REG_ECX,kind)
    return run(0x43b6d0,0,(0,))
checks=0
for kind in (0,32,37,38,65,66,2,3,5,12,43,70):
    maximum=r(0x662350+4*kind)//256+(r(0x660e00+2*kind,2) if r(0x6647b0+kind,1) else 0)
    for health in (1,maximum//2-1,maximum//2):
        assert bool(eligible(kind,health))==(kind in (0,32,37,38,65,66) or health>=maximum//2),(kind,health,maximum)
        checks+=1
half=(r(0x662350+4*70)//256+r(0x660e00+2*70,2))//2
assert not eligible(70,half-25,24) and eligible(70,half-25,25)
print(checks+2,'PC health threshold cases passed')
