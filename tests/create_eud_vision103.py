#!/usr/bin/env python3
"""Create retained vision scenes plus a CC0 sight12 save/replay variant."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import chunk, action, unit, trigger, mpq

def scene(eud=True):
    sections=base('Vision sight12 original regression103')
    # First authored unit keeps classic slot0 in both solo and multiplayer.
    sections['UNIT']=(unit(84,0,1536,1536,1)+unit(0,0,256,256,2)+
                      unit(42,11,1024,1536,3)+unit(0,1,512,256,4))
    sections['TRIG']=b''
    if eud:
        address=0x59cca8+0x120
        sections['TRIG']=b''.join([
            trigger([memory_condition(0x57f23c,1,comparison=0)],
                    [memory(0x57f1ec,1),memory(0x57f1f0,6),memory(0x57f1f4,4),
                     memory(0x663238+84,12,mask=255),
                     memory(address,0x80000200,mask=0xff00ff00),
                     action(45,group=0,unit=125,value=1,modifier=7)]),
            trigger([memory_condition(0x57f23c,150,comparison=0)],
                    [memory(address,0x00000400,mask=0xff00ff00),
                     action(45,group=0,unit=125,value=2,modifier=7)]),
            trigger([memory_condition(0x57f23c,300,comparison=0)],
                    [memory(address,0,mask=0xff00ff00),
                     action(45,group=0,unit=125,value=3,modifier=7)])])
    return mpq(b''.join(chunk(tag,data)for tag,data in sections.items()))

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True)
    a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    from create_eud_vision100 import scene as retained_scene
    for eud in (False,True):
        path=a.output_dir/('vision100-eud.scx' if eud else 'vision100-ordinary.scx')
        data=retained_scene(eud);path.write_bytes(data)
        print(json.dumps(dict(file=path.name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True)))
    path=a.output_dir/'vision103-eud-sight12.scx';data=scene(True);path.write_bytes(data)
    print(json.dumps(dict(file=path.name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True)))
if __name__=='__main__':main()
