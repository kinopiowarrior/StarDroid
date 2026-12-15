#!/usr/bin/env python3
"""Original CC0 scenario: authored speed edits, waits and real movement."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import chunk, action, condition, trigger, mpq

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output-dir',type=Path,required=True)
    args=parser.parse_args();args.output_dir.mkdir(parents=True,exist_ok=True)
    sections=base('EUD timing99 original regression')
    sections['TRIG']=(trigger([memory_condition(0x51ce88,1)],
        [action(45,group=0,unit=126,value=1,modifier=7)])+
        trigger([memory_condition(0x51ce88,1000)],
        [action(45,group=0,unit=126,value=2,modifier=7)])+
        trigger([condition(22)],[memory(0x5124f0,21),
        action(4,time=1008),memory(0x5124f0,7),action(4,time=1008),
        memory(0x5124f0,42)]))
    chk=b''.join(chunk(tag,data)for tag,data in sections.items())
    data=mpq(chk);path=args.output_dir/'eud99-timing.scx';path.write_bytes(data)
    print(json.dumps(dict(file=path.name,sha256=hashlib.sha256(data).hexdigest(),
                         license='CC0-1.0',original=True)))
if __name__=='__main__':main()
