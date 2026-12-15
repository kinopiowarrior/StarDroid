#!/usr/bin/env python3
"""Original CC0 classic CUnit status-timer regression and omitted-write control."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,unit,trigger,mpq,strings

def scene(enabled=True):
    name='EUD status timers108'+('' if enabled else ' control')
    s=base(name)
    s['STR ']=strings([name,'CC0-1.0. Raynor receives raw timer writes: faster attack cooldown, overlapping disables, matrix expiry, irradiation and plague damage. Raw timers do not cast spells or add overlays.',
        'Status timer test: inspect Raynor health over 12 seconds. Raw timers do not create spell overlays.'])
    s['UNIT']=unit(20,0,256,256,1)+unit(0,1,1536,1536,2)
    address=0x59cca8
    stages=[(2,[(0x114,32<<8,0xff00)]),
            (32,[(0x114,4<<24,0xff000000)]),
            (80,[(0x110,(20*256)<<16,0xffff0000),(0x114,4|(4<<16),0xff00ff)]),
            (128,[(0x118,3|(3<<16)|(3<<24),0xffff00ff)]),
            (176,[(0x118,4<<8,0xff00),(0x124,6,0xff)])]
    t=[]
    for index,(frame,writes) in enumerate(stages):
        actions=[memory(address+offset,value,mask=mask) for offset,value,mask in writes] if enabled else []
        actions.append(action(45,group=0,unit=120+index,value=1,modifier=7))
        if index==0:actions.append(action(9,text=3))
        t.append(trigger([memory_condition(0x57f23c,frame,comparison=0)],actions))
    s['TRIG']=b''.join(t)
    return mpq(b''.join(chunk(k,v) for k,v in s.items()))

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    for enabled in (True,False):
        f=a.output_dir/('eud-status108.scx' if enabled else 'eud-status108-control.scx');f.write_bytes(scene(enabled));print(json.dumps(dict(file=str(f),sha256=hashlib.sha256(f.read_bytes()).hexdigest(),license='CC0-1.0',original=True,timerWrites=enabled)))
if __name__=='__main__':main()
