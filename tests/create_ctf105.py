#!/usr/bin/env python3
"""Original CC0 flag lifecycle fixtures. No community map is altered."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory_condition,DEATH
from create_ums_fixtures89 import unit,condition,action,trigger,chunk,mpq

def make(eud):
 sec=base('Flag lifecycle105 '+('EUD' if eud else 'UMS'))
 # Human Terran flag beacons (198), two enemy workers; no auto combat.
 sec['UNIT']=b''.join([unit(198,0,256,256,1),unit(198,1,768,256,2),unit(7,0,256,512,3),unit(7,1,768,512,4)])
 sec['FORC']=bytes([0,1,0,0,0,0,0,0])+bytes(8)+bytes([0,0,0,0])
 records=[]
 if eud:records.append(trigger([memory_condition(DEATH,0,mask=0)],[action(3)]))
 # Native flag ownership/counts drive authored UMS score. A switch arms only
 # after flag creation, so the initial empty count cannot award a capture.
 records += [trigger([condition(2,group=1,unit=215,count=1,comparison=0)],[action(13,group=0,value=0,modifier=4)])]
 records += [trigger([condition(11,group=0,count=0,comparison=2),condition(2,group=1,unit=215,count=0,comparison=10)], [action(27,group=0,value=1,unit=7,modifier=8)])]
 sec['TRIG']=b''.join(records)
 return mpq(b''.join(chunk(k,v) for k,v in sec.items()))
def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
 for eud in (False,True):
  name='ctf105-'+('eud' if eud else 'ums')+'.scx';data=make(eud);(a.output_dir/name).write_bytes(data)
  rows.append(dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True))
 (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
