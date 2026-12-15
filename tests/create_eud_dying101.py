#!/usr/bin/env python3
"""Original CC0 pending-death and secondary-order DWORD regression scenes."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import chunk, action, trigger, unit, mpq, strings

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True)
    a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    for authored in (False,True):
        sec=base('EUD101 pending death and secondary orders')
        sec['STR ']=strings(['EUD101 pending death and secondary orders',
            ('The Ghost survives an authored Kill by replacing its pending death order. Its retained raw order flag keeps it stationary. '
             'Move the Marine normally. The native harness also checks energy, secondary-order data, saves and replays. Original CC0-1.0 scene.')
            if authored else 'Native harness field fixture; opening this map alone does not run its assertions. Original CC0-1.0 scene.'])
        sec['UNIT']=unit(1,0,256,256,1)+unit(7,1,512,256,2)+unit(0,0,768,256,3)
        scripts=[trigger([memory_condition(0x57f23c,0,comparison=0)],[memory(0x6509a0,0),action(3)])]
        if authored:
            u=0x59cca8
            # A scripted Kill schedules Die. The same authored trigger edits
            # energy and replaces the order before its cleanup handler runs.
            scripts.append(trigger([memory_condition(0x57f23c,8,comparison=0)],
                [action(22,group=0,unit=1),memory(u+0xa0,0xc8000000,mask=0xffff0000),
                 memory(u+0x4c,3<<8,mask=0xff00),memory(u+0xe8,0xa1b2c3d4),
                 memory(0x58f524,1)]))
        sec['TRIG']=b''.join(scripts)
        name='eud101-pending-death'+(''if authored else'-fields')+'.scx'
        raw=mpq(b''.join(chunk(tag,data)for tag,data in sec.items()));(a.output_dir/name).write_bytes(raw)
        print(json.dumps(dict(file=name,sha256=hashlib.sha256(raw).hexdigest(),license='CC0-1.0',original=True)))

if __name__=='__main__':main()
