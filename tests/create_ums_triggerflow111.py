#!/usr/bin/env python3
"""Original CC0 ordinary/EUD trigger-result fixtures, not community maps."""
import argparse, struct
from pathlib import Path
from create_eud_vm95 import base, with_flags, memory_condition, memory, DEATH, CP
from create_ums_fixtures89 import condition, action, trigger, chunk, mpq

def main():
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    for eud in (False,True):
        s=base('UMS111 continued-game trigger result')
        s['OWNR']=bytes([6,5,0,0,0,0,0,0,0,0,0,7])
        rows=[]
        if eud: rows.append(trigger([memory_condition(DEATH,0,mask=0)],[action(3)]))
        rows.append(with_flags(trigger([condition(22)],[action(45,unit=15,value=1,modifier=8),action(3)]),2))
        rows.append(trigger([condition(22)],[action(45,unit=15,value=1,modifier=8),action(3)],owners=(1,)))
        s['TRIG']=b''.join(rows)
        (a.output/('triggerflow111-'+('eud' if eud else 'ordinary')+'.scx')).write_bytes(mpq(b''.join(chunk(k,v)for k,v in s.items())))
    for result in (2,56):
        s=base('UMS111 EUD blocked result cursor')
        s['OWNR']=bytes([6,5,0,0,0,0,0,0,0,0,0,7])
        s['TRIG']=trigger([memory_condition(DEATH,0,mask=0)],[action(3)])+with_flags(trigger([condition(22)],[action(45,unit=15,value=1,modifier=8),action(result),action(45,unit=15,value=10,modifier=8)]),2)
        (a.output/f'triggerflow111-eud-blocked{result}.scx').write_bytes(mpq(b''.join(chunk(k,v)for k,v in s.items())))
    for cp in (1,8):
        s=base('UMS111 EUD continued result CurrentPlayer')
        s['OWNR']=bytes([6,5,0,0,0,0,0,0,0,0,0,7])
        s['TRIG']=trigger([condition(22)],[memory(CP,cp),action(3)])+with_flags(trigger([condition(22)],[action(45,group=0,unit=15,value=1,modifier=8),action(3)]),2)
        (a.output/f'triggerflow111-eud-cp{cp}.scx').write_bytes(mpq(b''.join(chunk(k,v)for k,v in s.items())))
if __name__=='__main__':main()
