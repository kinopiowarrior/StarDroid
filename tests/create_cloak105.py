#!/usr/bin/env python3
"""Original CC0 fixture for authored cloak aura and retail None-weapon DAT alias."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory
from create_ums_fixtures89 import chunk,condition,trigger,unit,mpq

def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 sec=base('Cloak105 authored None weapon aura');sec['UNIx']=bytes([1])*228+sec['UNIx'][228:];sec['UNIT']=unit(42,0,512,512,1)+unit(0,0,552,512,2)+unit(0,0,832,512,3)
 sec['TRIG']=trigger([condition(22)],[memory(0x657678,0x10040),memory(0x59cca8+0xa4,131<<16,mask=0xff0000)],owners=(0,))
 data=mpq(b''.join(chunk(k,v)for k,v in sec.items()));name='cloak105-none-aura.scx';(a.output_dir/name).write_bytes(data)
 (a.output_dir/'fixtures.json').write_text(json.dumps([dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True)],indent=2)+'\n')
if __name__=='__main__':main()
