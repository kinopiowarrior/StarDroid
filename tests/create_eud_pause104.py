#!/usr/bin/env python3
"""Original CC0 authored pause allowance regression archives."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition,DEATH
from create_ums_fixtures89 import chunk,strings,condition,action,trigger,mpq

def scene(kind):
 sec=base('EUD pause '+kind+'104')
 sec['OWNR']=bytes([6,6,0,0,0,0,5,0,0,0,0,7])
 sec['STR ']=strings(['EUD pause '+kind+'104','CC0-1.0 original pause-budget fixture.'])
 if kind=='inert':records=[trigger([memory_condition(DEATH,0,mask=0)],[action(3)])]
 else:records=[trigger([condition(22)],[memory(0x58d718,0x05000100),memory(0x58d71c,0xff030201)])]
 sec['TRIG']=b''.join(records);return b''.join(chunk(k,v)for k,v in sec.items())
def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
 for kind in ('inert','authored'):
  chk=scene(kind);data=mpq(chk);name='eud104-pause-'+kind
  (a.output_dir/(name+'.scx')).write_bytes(data)
  rows.append(dict(kind=kind,file=name+'.scx',sha256=hashlib.sha256(data).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True))
 (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
