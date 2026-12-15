#!/usr/bin/env python3
"""Create an original CC0 packed-session-word regression scene."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,unit,trigger,mpq

def scene():
    sections=base('Session word100 original regression')
    sections['OWNR']=bytes([6]*8+[0,0,0,7])
    sections['SIDE']=bytes([0,1,2,0,1,2,0,1,1,1,1,7])
    sections['UNIT']=b''.join(unit(0,p,256+p*160,256,1+p)for p in range(8))
    triggers=[]
    for p in range(8):
        # A complete subtract/restore reader and owner-local race condition.
        triggers.append(trigger([memory_condition(0x57f1e0,(p%3)<<16,mask=0x00ff0000)],
            [memory(0x57f1e0,1,modifier=9),memory(0x57f1e0,1,modifier=8),
             action(45,group=13,unit=125,value=1,modifier=8),action(3)],owners=(p,)))
        for count in range(9):
            triggers.append(trigger([memory_condition(0x57f1e0,count<<8,mask=0xff00)],
                [action(45,group=13,unit=126,value=count,modifier=7),action(3)],owners=(p,)))
        for solo in range(2):
            triggers.append(trigger([memory_condition(0x57f1e0,solo<<24,mask=0xff000000)],
                [action(45,group=13,unit=127,value=solo+1,modifier=7),action(3)],owners=(p,)))
    sections['TRIG']=b''.join(triggers)
    return mpq(b''.join(chunk(tag,data)for tag,data in sections.items()))

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args()
    a.output_dir.mkdir(parents=True,exist_ok=True);path=a.output_dir/'session100-eud.scx';data=scene();path.write_bytes(data)
    print(json.dumps(dict(file=path.name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True)))
if __name__=='__main__':main()
