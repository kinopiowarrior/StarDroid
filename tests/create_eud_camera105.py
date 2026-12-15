#!/usr/bin/env python3
"""CC0 authored current-origin transactions and sequential CenterView controls."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,trigger,mpq
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 s=base('Current camera105');loc=bytearray(s['MRGN']);struct.pack_into('<4IHH',loc,20,1000,900,1000,900,0,0);s['MRGN']=bytes(loc)
 def key(k):
  address=0x596a18+k;shift=(address&3)*8;return memory_condition(address&~3,1<<shift,mask=255<<shift)
 s['TRIG']=b''.join([
  trigger([key(65)],[memory(0x628448,160),memory(0x6284a8,640),action(45,group=0,unit=127,value=1,modifier=7)]),
  trigger([key(66)],[action(10,location=2),memory(0x62848c,256),action(45,group=0,unit=127,value=2,modifier=7)]),
  trigger([key(67)],[memory(0x62848c,800),action(10,location=2),action(45,group=0,unit=127,value=3,modifier=7)])])
 f=a.output_dir/'eud-camera-origin105.scx';f.write_bytes(mpq(b''.join(chunk(k,v)for k,v in s.items())));print(json.dumps(dict(file=str(f),sha256=hashlib.sha256(f.read_bytes()).hexdigest(),license='CC0-1.0')))
