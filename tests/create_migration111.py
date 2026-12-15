#!/usr/bin/env python3
"""Generate original CC0 ordinary/EUD fixtures for actual build110 save exports."""
from pathlib import Path
import argparse, hashlib, json
from create_ums_fixtures89 import mpq, scenario, chunk, action, trigger
from create_eud_vm95 import memory_condition, DEATH

def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
 result={}
 for name in ('ordinary','eud'):
  chk=scenario('settings')
  if name=='eud':chk+=chunk('TRIG',trigger([memory_condition(DEATH,0,mask=0)],[action(3)]))
  raw=mpq(chk);path=a.output/(name+'.scx');path.write_bytes(raw)
  result[name]=dict(path=str(path.resolve()),sha256=hashlib.sha256(raw).hexdigest(),license='CC0-1.0')
 print(json.dumps(result))
if __name__=='__main__':main()
