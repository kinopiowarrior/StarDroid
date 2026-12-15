#!/usr/bin/env python3
"""Original CC0 authored CImage frame-pair regression."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,unit,action,trigger,mpq
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 s=base('Image frame105');s['UNIT']=unit(0,0,512,512,1)
 s['TRIG']=trigger([memory_condition(0x596a58,0x100,mask=0xff00)],
  [memory(0x57d740,17<<16,mask=0xffff0000),action(45,group=0,unit=127,value=1,modifier=8),action(3)])
 f=a.output_dir/'eud-image-frame105.scx';f.write_bytes(mpq(b''.join(chunk(k,v)for k,v in s.items())));print(json.dumps(dict(file=str(f),sha256=hashlib.sha256(f.read_bytes()).hexdigest(),license='CC0-1.0')))

 s['THG2']=b''.join(struct.pack('<HHHBBH',8,x,512,11,0,0x1000)for x in(600,650))
 s['TRIG']=trigger([memory_condition(0x596a58,0x100,mask=0xff00)],
  [memory(0x57d740,1<<16,mask=0xffff0000),action(45,group=0,unit=127,value=1,modifier=8),action(3)])
 f=a.output_dir/'eud-image-empty105.scx';f.write_bytes(mpq(b''.join(chunk(k,v)for k,v in s.items())));print(json.dumps(dict(file=str(f),sha256=hashlib.sha256(f.read_bytes()).hexdigest(),license='CC0-1.0')))
