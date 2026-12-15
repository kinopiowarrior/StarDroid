#!/usr/bin/env python3
"""CC0 real Interceptor/Scarab builds whose authored trigger clears the active queue."""
from pathlib import Path
import argparse,json,hashlib
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,unit,condition,action,trigger,mpq

def scene(parent,fighter,label):
 s=base('Fighter queue105 '+label);s['UNIT']=unit(parent,0,512,512,1)
 at=0x660428+fighter*2;shift=(at&3)*8
 s['TRIG']=b''.join([
  trigger([condition(22)],[memory(at&~3,120<<shift,mask=65535<<shift),action(26,group=0,value=1000,modifier=7)]),
  trigger([memory_condition(0x59cca8+0xe0,0x20000,mask=0xff0000),memory_condition(0x59cca8+0x98,fighter,mask=65535)],
   [memory(0x59cca8+0x98,228,mask=65535),action(45,group=0,unit=127,value=1,modifier=7)])])
 return mpq(b''.join(chunk(k,v)for k,v in s.items()))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 for parent,fighter,label in [(72,73,'interceptor'),(83,85,'scarab')]:
  f=a.output_dir/('eud-fighter-queue105-'+label+'.scx');f.write_bytes(scene(parent,fighter,label));print(json.dumps(dict(file=str(f),sha256=hashlib.sha256(f.read_bytes()).hexdigest(),license='CC0-1.0')))
