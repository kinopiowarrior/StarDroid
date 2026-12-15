#!/usr/bin/env python3
"""Original CC0 fixture for raw DroneBuild target-mismatch cleanup."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory
from create_ums_fixtures89 import chunk,condition,trigger,unit,mpq

def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 sec=base('DroneBuild105 target mismatch');sec['UNIT']=unit(0,0,256,256,1)+unit(43,0,512,256,2)
 sec['TRIG']=trigger([condition(22)],[memory(0x59cca8+0x58,0),memory(0x59cca8+0x4c,26<<8,mask=0xff00),memory(0x59cca8+0xdc,0x200000,mask=0x200000)],owners=(0,))
 data=mpq(b''.join(chunk(k,v)for k,v in sec.items()));name='drone105-order-mismatch.scx';(a.output_dir/name).write_bytes(data)
 (a.output_dir/'fixtures.json').write_text(json.dumps([dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True)],indent=2)+'\n')
if __name__=='__main__':main()
