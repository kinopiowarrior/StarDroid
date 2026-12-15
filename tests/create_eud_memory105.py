#!/usr/bin/env python3
"""Original CC0 regression for live CUnit data, flight repulsion and chat modes."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,unit,trigger,mpq,strings,condition

def scene():
 s=base('EUD common memory105')
 s['STR ']=strings(['EUD common memory105','CC0-1.0. Three Wraiths. Original triggers edit the first live unit reserved word and flight state; chat modes award resources.'])
 s['OWNR']=bytes([6,6,6,0,0,0,0,0,0,0,0,7])
 s['UNIT']=b''.join(unit(8,p,256+p*160,256,p+1) for p in range(3))
 t=[trigger([memory_condition(0x57f23c,2)], [memory(0x59cca8+0x14c,0),memory(0x59cca8+0x8c,0x06051234),memory(0x57eee8,0x4e040000,mask=0xffff0000),memory(0x57eeec,0x64656d61),memory(0x57eef0,0x00353031)])]
 for p in range(3):
  for mode in range(5):
   t.append(trigger([memory_condition(0x68c144,mode)], [action(45,group=13,unit=120+mode,value=1,modifier=8),action(3)],owners=(p,)))
 t.append(trigger([memory_condition(0x59cca8+0x8c,0x1234,mask=0xffff)], [action(26,group=0,value=1234,modifier=7)]))
 t.append(trigger([condition(22)],[action(26,group=21,unit=1,value=4321,modifier=7)]))
 t.append(trigger([condition(4,group=21,count=4321,comparison=10,extra=1)],[action(45,group=0,unit=126,value=1,modifier=7)]))
 t.append(trigger([condition(22)],[action(45,group=13,unit=125,value=1,modifier=8),action(3)],owners=(18,)))
 s['TRIG']=b''.join(t)
 return mpq(b''.join(chunk(k,v) for k,v in s.items()))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 f=a.output_dir/'eud-common-memory105.scx';f.write_bytes(scene());print(json.dumps(dict(file=str(f),sha256=hashlib.sha256(f.read_bytes()).hexdigest(),license='CC0-1.0',original=True)))
