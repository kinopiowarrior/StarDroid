#!/usr/bin/env python3
"""Original CC0 pending-death no-op regression maps."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import chunk, action, trigger, unit, mpq, strings

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True)
    a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for kind in ('inert','authored','energy'):
        authored=kind!='inert';energy=kind=='energy'
        sec=base('EUD105 pending death unchanged stores')
        sec['STR ']=strings(['EUD105 pending death unchanged stores','CC0-1.0 original regression: zero HP, Kill, and unchanged pending-death HP writes.'])
        sec['UNIT']=unit(1,0,256,256,1)+unit(7,1,512,256,2)
        scripts=[trigger([memory_condition(0x57f23c,0,comparison=0)],[memory(0x6509a0,0),action(3)])]
        if authored:
            initial=[memory(0x59cca8+0xa0,0xc8000000,mask=0xffff0000)]if energy else[]
            scripts.append(trigger([memory_condition(0x57f23c,8,comparison=0)],initial+
                [memory(0x59cca8+8,0),action(22,group=0,unit=1),
                 memory(0x59cca8+8,0),memory(0x59cca8+8,0,mask=0xff00),memory(0x58f524,105)]))
            retained=[memory(0x59cca8+8,0)]
            if energy:retained += [memory(0x59cca8+0xa0,0x80000000,modifier=9),memory(0x59cca8+0xa0,0x80000000,modifier=8),memory(0x59cca8+0xa0,0x12340000,mask=0xffff0000),memory(0x59cca8+0x4c,0x10000,modifier=9),memory(0x59cca8+0x4c,0x10000,modifier=8)]
            scripts.append(trigger([memory_condition(0x57f23c,10,comparison=0)],retained+[memory(0x58f524,106)]))
        sec['TRIG']=b''.join(scripts)
        chk=b''.join(chunk(tag,data)for tag,data in sec.items());raw=mpq(chk)
        name='eud105-noop-'+kind+'.scx';(a.output_dir/name).write_bytes(raw)
        rows.append(dict(file=name,sha256=hashlib.sha256(raw).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
