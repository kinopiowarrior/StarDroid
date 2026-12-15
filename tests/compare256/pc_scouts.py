"""Check automatic Observer orders in the PC town manager using an empty region list."""
from pathlib import Path
import os,sys,itertools
if len(sys.argv)!=3:raise SystemExit('pc_scouts.py EXE TABLE_DIR')
os.environ['STARDROID_CHECK236']=sys.argv.pop()
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'compare236'))
from base import uc,run,w,r
def check(race,owned,off):
    player=0x68fee8
    uc.mem_write(player,bytes(0x4e8))
    w(0x6d5bfc,0x727000)
    w(0x727000,1,2)
    w(0x57eee8,1,1)
    w(0x57eee9,race,1)
    w(0x690100,32+8*off)
    w(0x5832e4,owned)
    run(0x43f990,0,(0,))
    n=r(0x6900f8,1)
    requests=[(r(i,1),r(i+1,1),r(i+2,2))for i in range(0x68ff00,0x68ff00+8*n,8)]
    assert requests==[(80,8,84)]*(max(0,2-owned) if race==2 and not off else 0),(race,owned,off,requests)
for args in itertools.product(range(3),range(4),range(2)):check(*args)
print('PASS 24 PC Observer count, race and transport-switch cases')
