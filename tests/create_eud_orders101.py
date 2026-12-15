#!/usr/bin/env python3
"""Original CC0 orders.dat targeting and queue eligibility regression."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,condition,action,trigger,mpq,unit

def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 for eud in (True,False):
  sec=base('EUD101 orders targeting and queue regression' if eud else 'Orders101 ordinary control')
  sec['UNIT']+=unit(1,0,1024,1024,3)+unit(3,1,1216,1024,4)
  actions=[memory(0x664bb4,0x10000,mask=0xff0000),memory(0x664bb4,0x10000,modifier=8),memory(0x665790,0x100,mask=0xff00),memory(0x665790,0x100,modifier=8),memory(0x665704,2<<16,mask=0xff0000)]
  sec['TRIG']=b''.join([trigger([condition(22)],actions),trigger([memory_condition(0x664bb4,0x20000,mask=0xff0000),memory_condition(0x665790,0x200,mask=0xff00)],[action(26,group=0,value=7,modifier=8),action(3)])]) if eud else trigger([condition(22)],[action(26,group=0,value=7,modifier=8),action(3)])
  archive=mpq(b''.join(chunk(k,v)for k,v in sec.items()));name='orders101-'+('eud'if eud else'ordinary')+'.scx';(a.output_dir/name).write_bytes(archive)
  print(json.dumps(dict(file=name,sha256=hashlib.sha256(archive).hexdigest(),license='CC0-1.0',original=True)))
if __name__=='__main__':main()
