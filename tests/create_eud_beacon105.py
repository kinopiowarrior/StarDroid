#!/usr/bin/env python3
"""CC0 authored Carrier removal and all six beacon types, exercising recycled native storage."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,unit,condition,action,trigger,mpq

def scene(beacon):
 s=base('Beacon reuse105 '+str(beacon));s['UNIT']=unit(72,0,512,512,1)
 locations=bytearray(s['MRGN']);struct.pack_into('<4IHH',locations,20,256,256,288,288,0,0);s['MRGN']=bytes(locations)
 s['TRIG']=b''.join([
  trigger([condition(22)],[memory(0x6509a0,0),action(3)]),
  trigger([memory_condition(0x57f23c,16,comparison=0)],[action(24,group=0,unit=72)]),
  trigger([memory_condition(0x57f23c,48,comparison=0)],[action(44,location=2,group=0,unit=0,modifier=1),action(44,location=1,group=0,unit=beacon,modifier=1)]),
 ])
 return mpq(b''.join(chunk(k,v)for k,v in s.items()))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 for beacon in range(194,200):
  f=a.output_dir/('eud-beacon-reuse105-'+str(beacon)+'.scx');f.write_bytes(scene(beacon));print(json.dumps(dict(file=str(f),sha256=hashlib.sha256(f.read_bytes()).hexdigest(),license='CC0-1.0')))
