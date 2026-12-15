#!/usr/bin/env python3
"""Original CC0 shared data regression: reserved BWGame memory and DAT writes."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,condition,action,trigger,mpq,unit
def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 sec=base('EUD99 shared data regression');sec['UNIT']+=unit(106,0,1024,1024,3)
 actions=[memory(0x58f44c,0x12345678),memory(0x5967ec,0xfedcba98),memory(0x58f524,0xa1b2c3d4),memory(0x58f524,0x5500,mask=0xff00)]
 for col in (0x668aa0,0x66c538,0x66b1b0,0x66a210,0x667b00,0x666778,0x66d8c0):actions.append(memory(col+937*4,185))
 sec['TRIG']=b''.join([trigger([condition(22)],actions),trigger([memory_condition(0x58f524,0xa1b255d4)],[memory(0x58f528,1,modifier=8),action(3)])])
 archive=mpq(b''.join(chunk(k,v) for k,v in sec.items()));name='eud99-data-runtime.scx';(a.output_dir/name).write_bytes(archive)
 print(json.dumps(dict(file=name,sha256=hashlib.sha256(archive).hexdigest(),license='CC0-1.0',original=True)))
if __name__=='__main__':main()
