#!/usr/bin/env python3
"""Original CC0 scenarios for direct closed-player trigger selectors."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base, memory, memory_condition, CP
from create_ums_fixtures89 import chunk, action, condition, trigger, mpq

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output-dir',type=Path,required=True)
    args=parser.parse_args();args.output_dir.mkdir(parents=True,exist_ok=True)
    for kind in ('ordinary','eud-network','eud-solo'):
        eud=kind!='ordinary'
        sections=base('Explicit owner99 original regression')
        # Closing the second human removes its preplaced unit in solo. Both
        # variants exercise the next real allocation, without a free-slot write.
        target=0x59cca8+(1699 if kind=='eud-solo' else 1698)*336+0x10
        sections['TRIG']=b''
        if eud:
            sections['TRIG']=(
                trigger([memory_condition(0x58a364,0,mask=0)],
                        [action(11,location=1,group=4,value=1,unit=58,modifier=1)])+
                trigger([condition(2,group=4,unit=58,count=1),
                         condition(3,location=1,group=4,unit=58,count=1)],
                        [action(45,group=0,unit=125,value=1,modifier=7),
                         action(48,location=1,group=4,value=10,unit=58,modifier=1),
                         memory(target,0x00400040),memory(CP,5),
                         action(44,location=1,group=13,unit=8,modifier=1),memory(CP,0)])+
                trigger([memory_condition(target,0x00400040),
                         condition(2,group=5,unit=8,count=1),
                         condition(3,location=1,group=10,unit=58,count=1)],
                        [action(45,group=0,unit=126,value=1,modifier=7),
                         action(48,location=1,group=5,value=10,unit=8,modifier=1),
                         action(44,location=1,group=17,unit=84,modifier=1)]))
        raw=mpq(b''.join(chunk(tag,data)for tag,data in sections.items()))
        path=args.output_dir/('owners99-'+kind+'.scx')
        path.write_bytes(raw)
        print(json.dumps(dict(file=path.name,sha256=hashlib.sha256(raw).hexdigest(),license='CC0-1.0',original=True)))
if __name__=='__main__':main()
