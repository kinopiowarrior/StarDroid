#!/usr/bin/env python3
"""Original CC0 pending-death gathering/collision-flag regression maps."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import chunk, action, trigger, unit, mpq, strings

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True)
    a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for authored in (False,True):
        sec=base('EUD105 pending death collision flag')
        sec['STR ']=strings(['EUD105 pending death collision flag','CC0-1.0 original regression: Kill then raw gathering collision flag before native death cleanup.'])
        sec['UNIT']=unit(1,0,256,256,1)+unit(7,1,512,256,2)
        scripts=[trigger([memory_condition(0x57f23c,0,comparison=0)],[memory(0x6509a0,0),action(3)])]
        if authored:
            scripts.append(trigger([memory_condition(0x57f23c,8,comparison=0)],
                [memory(0x59cca8+8,0),action(22,group=0,unit=1),
                 memory(0x59cca8+8,0x4dd6600),memory(0x59cca8+0xdc,0xffffffff,mask=0x800000),memory(0x59cca8+0xe0,0x100,mask=0xff00),memory(0x58f524,105)]))
        sec['TRIG']=b''.join(scripts)
        chk=b''.join(chunk(tag,data)for tag,data in sec.items());raw=mpq(chk)
        name='eud105-pendingstatus-'+('authored'if authored else'inert')+'.scx';(a.output_dir/name).write_bytes(raw)
        rows.append(dict(file=name,sha256=hashlib.sha256(raw).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
