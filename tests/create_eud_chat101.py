#!/usr/bin/env python3
"""Create an original CC0 chat-state and keyboard-gate regression scene."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,unit,trigger,mpq,strings,condition

def scene():
    sections=base('Chat editing101 original regression')
    sections['STR ']=strings(['Chat editing101 original regression','Original CC0-1.0. Hold Insert to gain minerals or Delete to gain gas. Open Message: both hotkeys pause until chat closes.'])
    sections['OWNR']=bytes([6]*8+[0,0,0,7])
    sections['UNIT']=b''.join(unit(0,p,256+p*160,256,1+p)for p in range(8))
    triggers=[]
    for p in range(8):
        for mode in range(3):
            triggers.append(trigger([memory_condition(0x68c144,mode)],
                [memory(0x68c144,mode,modifier=9),memory(0x68c144,mode,modifier=8),
                 action(45,group=13,unit=127,value=mode,modifier=7),action(3)],owners=(p,)))
        for key,mask,counter,resource,amount in [(0x2d,0x100,125,0,7),(0x2e,0x10000,126,1,9)]:
            triggers.append(trigger([memory_condition(0x68c144,0),memory_condition(0x596a44,mask,mask=mask)],
                [action(45,group=13,unit=counter,value=1,modifier=8),action(26,group=13,unit=resource,value=amount,modifier=8),action(3)],owners=(p,)))
    sections['TRIG']=b''.join(triggers)
    return mpq(b''.join(chunk(tag,data)for tag,data in sections.items()))

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    path=a.output_dir/'chat101-eud.scx';data=scene();path.write_bytes(data)
    print(json.dumps(dict(file=path.name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True)))
    ordinary=base('Chat101 ordinary regression');ordinary['TRIG']=trigger([condition(22)],[action(3)])
    (a.output_dir/'chat101-ordinary.scx').write_bytes(mpq(b''.join(chunk(tag,body)for tag,body in ordinary.items())))
if __name__=='__main__':main()
