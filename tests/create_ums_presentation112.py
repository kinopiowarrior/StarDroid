#!/usr/bin/env python3
"""Original CC0 ordinary and live-EUD UMS presentation fixtures."""
import argparse,hashlib,json,struct
from pathlib import Path
from create_ums_fixtures89 import chunk,action,condition,trigger,mpq
from create_eud_vm95 import base,memory,CP,DEATH
from create_ums_center111 import make as ordinary_center
from create_ums_cinematic111 import make as ordinary_cinematic

def make(kind):
 s=base('EUD presentation112 '+kind);s['OWNR']=bytes([6,0,0,0,0,0,5,0,0,0,0,7]);s['MBRF']=b''
 loc=bytearray(s['MRGN']);struct.pack_into('<4IHH',loc,20,1880,1880,1920,1920,0,0);struct.pack_into('<4IHH',loc,40,380,380,420,420,0,0);s['MRGN']=bytes(loc)
 # Reserve payload backing in the original map; restore correctly rejects
 # any runtime attempt to invent a differently-sized STR allocation.
 s['STR ']+=bytes(max(0,256+2408-len(s['STR '])))
 # A preserved memory operation enables EUD while retaining a live predecessor
 # whose Current Player value can be changed during the suspended scroll.
 rows=[trigger([condition(22)],[memory(CP,0),action(3)])]
 if kind.startswith('center'):
  rows.append(trigger([condition(22)],[action(10,location=2),action(45,unit=222,value=1,modifier=7),action(10,location=3),action(45,unit=223,value=1,modifier=7)]))
 else:
  sequence=[action(5)]+([action(58)]if kind=='cinematic-locked'else[])+[action(4,time=10000),action(45,unit=222,value=1,modifier=7),action(3)]
  rows.append(trigger([condition(15,unit=222,count=0,comparison=10)],sequence))
 rows.append(trigger([condition(22)],[action(4,time=30000),action(45,unit=225,value=1,modifier=7)],owners=(6,)))
 s['TRIG']=b''.join(rows)
 return mpq(b''.join(chunk(k,v)for k,v in s.items()))
def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
 fixtures={**{'ums-center111-'+k:ordinary_center(k) for k in ('main','paused','shared')},**{'ums-cinematic111-'+k:ordinary_cinematic(k) for k in ('skip','locked','unlock','unpaused','shared')},**{'eud-presentation112-'+k:make(k)for k in ('center','cinematic','cinematic-locked')}}
 for name,data in fixtures.items():
  path=a.output_dir/(name+'.scx');path.write_bytes(data);rows.append(dict(file=path.name,sha256=hashlib.sha256(data).hexdigest(),bytes=len(data),license='CC0-1.0'))
 (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n');print(json.dumps(rows))
if __name__=='__main__':main()
