#!/usr/bin/env python3
"""Create a CC0 regression for staged raw unit weapon IDs."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import chunk, condition, action, trigger, mpq

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args()
 a.output_dir.mkdir(parents=True,exist_ok=True)
 s=base('EUD101 raw weapon IDs')
 s['TRIG']=(trigger([condition(22)],[
  memory(0x663798,0x8c0000,mask=0xff0000),memory(0x6617c0,0xff0000,mask=0xff0000),
  memory(0x6636b8,255,mask=255),memory(0x6616e0,140,mask=255),
  memory(0x6636b8,0,mask=255),memory(0x6616e0,130,mask=255)])+
  trigger([memory_condition(0x663798,0x8c0000,mask=0xff0000),memory_condition(0x6617c0,0xff0000,mask=0xff0000)],
  [memory(0x58f524,1,modifier=8),action(3)]))
 raw=mpq(b''.join(chunk(k,v) for k,v in s.items()));name='eud101-raw-weapon-ids.scx';(a.output_dir/name).write_bytes(raw)
 print(json.dumps(dict(file=name,sha256=hashlib.sha256(raw).hexdigest(),license='CC0-1.0',original=True)))
if __name__=='__main__':main()
