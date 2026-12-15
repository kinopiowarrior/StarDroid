#!/usr/bin/env python3
"""Original CC0 test for encoded weapon bytes and later native consumption."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import chunk, condition, action, trigger, mpq

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output-dir',type=Path,required=True)
    args=parser.parse_args();args.output_dir.mkdir(parents=True,exist_ok=True)
    sections=base('EUD100 encoded weapon bytes')
    # Preserve an unused weapon's encoded byte across simulation and saves.
    # The Marine weapon is restored in the same trigger before combat uses it.
    sections['TRIG']=(
        trigger([condition(22)],[memory(0x6566f8,255,mask=255),
            memory(0x656778,0xff,mask=255),memory(0x6566f8,1,mask=255)])+
        trigger([memory_condition(0x656778,255,mask=255)],
            [memory(0x58f524,1,modifier=8),action(3)]))
    raw=mpq(b''.join(chunk(tag,value)for tag,value in sections.items()))
    name='eud100-weapon-staging.scx';(args.output_dir/name).write_bytes(raw)
    print(json.dumps(dict(file=name,sha256=hashlib.sha256(raw).hexdigest(),license='CC0-1.0',original=True)))

if __name__=='__main__':main()
