"""Independent PC observations. Supply a kind-72 field trace on stdin and its SD_TERRAIN."""
import io,json,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'compare246'))
import pc_orders as orders
from pc_orders import *
from contextlib import redirect_stdout
seed_lines=sys.stdin.read().splitlines()
start=next(i for i,s in enumerate(seed_lines) if s.startswith('! 2 72 '))
original=orders.advance
grants=[]
for researched in (0,1):
    # The common test core starts both players with all abilities. Override
    # only the two opening Burrowing bits before the first PC update.
    state={'opened':False}
    def step(address):
        if not state['opened']:
            assert r(unit(2)+76,1)==1 and r(unit(2)+100,2)==41
            byte(0x58cf44+11,0)
            byte(0x58cf44+24+11,researched)
            state['opened']=True
        original(address)
    orders.advance=step
    with redirect_stdout(io.StringIO()):
        orders.play(seed_lines[start],iter(seed_lines[start+1:]))
    assert r(unit(2)+76,1)==0
    value=r(0x58cf44+11,1)
    grants.append(dict(original=researched,received=value))
    assert value==researched
orders.advance=original
hits=[]
for flags in (0,4,5):
    for amount in (1,6,13):
        a,t=unit(1),unit(2)
        prep(a,0,1,0x130001,40*256,252,1220)
        prep(t,41,0,462849,29*256,320,1344)
        write(read(t+12)+0x18,0x775000)
        write(0x775000+60,read(t+12))
        load_index([box(0,252,1220),box(41,320,1344)])
        byte(t+0x4d,0)
        byte(t+0x4e,0)
        byte(t+0x93,flags)
        w(t+0x98,149,2)
        rw(UC_X86_REG_ECX,t)
        run(0x4797b0,amount*256,(a,1,1))
        hp=read(t+8)
        assert hp==(29-amount)*256 and r(t+0x4d,2)==0
        hits.append(dict(flags=flags,hp=29,damage=amount,remaining256=hp))
print(json.dumps(dict(burrowing=grants,drone=hits),indent=2))
