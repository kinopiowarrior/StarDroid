#!/usr/bin/env python3
"""Original CC0 raw disabled/speed/cooldown status flag regression and control."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,unit,trigger,mpq,strings

def scene(enabled=True):
    name='EUD status flags110'+('' if enabled else ' control')
    s=base(name)
    s['STR ']=strings([name,'CC0-1.0. Raw disable, speed-upgrade and cooldown-upgrade flags; normal status expiry refreshes speed, then the unit resumes its Move order.'])
    s['UNIT']=unit(20,0,256,256,1)+unit(0,1,1536,1536,2)
    locations=bytearray(s['MRGN']);struct.pack_into('<4IHH',locations,20,1500,256,1500,256,0,0);s['MRGN']=bytes(locations)
    addr=0x59cca8
    stages=[(2,[action(46,location=1,group=0,unit=20,value=2,modifier=0)],0x30000400,0x30000400),
            (64,[],0,0x400),(128,[],0,0x30000000)]
    t=[]
    for i,(frame,actions,value,mask) in enumerate(stages):
        if enabled:actions.append(memory(addr+0xdc,value,mask=mask))
        # This common raw timer is identical in positive and control. Its
        # ordinary expiry invokes update_unit_speed and consumes the flag.
        if i in (0,2):actions.append(memory(addr+0x114,1<<8,mask=0xff00))
        actions.append(action(45,group=0,unit=120+i,value=1,modifier=7))
        t.append(trigger([memory_condition(0x57f23c,frame,comparison=0)],actions))
    s['TRIG']=b''.join(t)
    return mpq(b''.join(chunk(k,v) for k,v in s.items()))

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    for enabled in (True,False):
        f=a.output_dir/('eud-flags110.scx' if enabled else 'eud-flags110-control.scx');f.write_bytes(scene(enabled));print(json.dumps(dict(file=str(f),sha256=hashlib.sha256(f.read_bytes()).hexdigest(),license='CC0-1.0',original=True,statusFlagWrites=enabled)))
if __name__=='__main__':main()
