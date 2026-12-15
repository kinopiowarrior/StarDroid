#!/usr/bin/env python3
"""Original CC0 UMS fixtures for genuine engine161 replay/save compatibility."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import action,condition,trigger,chunk,mpq

def fixture(eud):
    sec=base('Legacy161 EUD fields' if eud else 'Legacy161 ordinary UMS')
    sec['OWNR']=bytes([6,1,0,0,0,0,0,0,0,0,0,7])
    ts=[trigger([condition(22)],[action(45,group=0,unit=125,value=1,modifier=8),action(3)])]
    if eud:
        # Old engines recover these unknown read/write operations. Each later
        # pass observes the same addresses, making save continuations sensitive
        # to accidentally enabling new adapters during restore or seek.
        for index,address in enumerate((0x6d0f60,0x6658f0,0x664e70,0x664db0)):
            ts.append(trigger([memory_condition(address,0)],
                [action(45,group=0,unit=126+index,value=1,modifier=8),action(3)]))
        for address in (0x6658f0,0x664e70,0x664db0):
            ts.append(trigger([condition(22)],[memory(address,0),action(3)]))
    sec['TRIG']=b''.join(ts)
    return mpq(b''.join(chunk(k,v) for k,v in sec.items()))

def main():
    p=argparse.ArgumentParser();p.add_argument('output',type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    rows=[]
    for eud in (False,True):
        name='legacy168-eud.scx' if eud else 'legacy168-ordinary.scx';b=fixture(eud);(a.output/name).write_bytes(b)
        rows.append({'file':name,'sha256':hashlib.sha256(b).hexdigest(),'bytes':len(b),'license':'CC0-1.0','original':True})
    (a.output/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n');print(json.dumps(rows))
if __name__=='__main__':main()
