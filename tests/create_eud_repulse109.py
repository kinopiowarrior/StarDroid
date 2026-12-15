#!/usr/bin/env python3
"""Original CC0 repulsion ABI scenes, including the bounded House pointer-reader recipe."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition,CP,DEATH
from create_ums_fixtures89 import chunk,condition,action,trigger,mpq,unit

def scene(kind):
 s=base('EUD repulsion109 '+kind);s['UNIT']=unit(8,0,128,128,1)+unit(0,1,1536,1536,2)
 if kind=='reader':
  # Same27-bit algorithm as House TRIG224..278: no initial base subtraction.
  # Restore the readonly pointer before the indirect write and pass boundary.
  ptr=0x6d5cd8;scratch=0x58d900
  ts=[trigger([condition(22)],[memory(CP,0),memory(scratch,0)])]
  for bit in range(28,1,-1):
   ts.append(trigger([memory_condition(ptr,DEATH+(1<<bit),comparison=0)],
                     [memory(ptr,1<<bit,9),memory(scratch,1<<bit,8),memory(CP,1<<(bit-2),8)]))
  for bit in range(28,1,-1):
   ts.append(trigger([memory_condition(scratch,1<<bit,comparison=0)],
                     [memory(ptr,1<<bit,8),memory(scratch,1<<bit,9)]))
  ts.append(trigger([condition(22)],[action(45,group=13,unit=0,value=0,modifier=7),memory(CP,0),action(45,group=0,unit=120,value=1,modifier=7)]))
 elif kind in ('low','high'):
  addr=0x15000000 if kind=='low' else 0x76000000
  ts=[trigger([memory_condition(DEATH,0,mask=0)],[memory(addr+0x7000,1,8),action(45,group=0,unit=120,value=1,modifier=8),action(3)])]
 else:ts=[trigger([memory_condition(DEATH,0,mask=0)],[action(3)])]
 s['TRIG']=b''.join(ts);return mpq(b''.join(chunk(k,v)for k,v in s.items()))
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 for kind in ('reader','low','high','control'):
  f=a.output_dir/('eud-repulse109-'+kind+'.scx');f.write_bytes(scene(kind));print(json.dumps(dict(file=str(f),sha256=hashlib.sha256(f.read_bytes()).hexdigest(),license='CC0-1.0',original=True)))
if __name__=='__main__':main()
