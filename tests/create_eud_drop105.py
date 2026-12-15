#!/usr/bin/env python3
"""CC0-1.0 original authored drop-window regression maps."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition,DEATH
from create_ums_fixtures89 import chunk,strings,condition,action,trigger,mpq

def scene(kind):
 sec=base('EUD drop '+kind+'105')
 sec['OWNR']=bytes([6,6,6,0,0,0,5,0,0,0,0,7])
 sec['STR ']=strings(['EUD drop '+kind+'105','CC0-1.0 original drop-window fixture.'])
 records=[trigger([memory_condition(DEATH,0,mask=0)],[action(3)])] if kind=='inert' else [trigger([condition(22)],[memory(0x59cc78,0xfff00000),memory(0x59cc80,2)])]
 sec['TRIG']=b''.join(records);return b''.join(chunk(k,v)for k,v in sec.items())
def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
 for kind in ('inert','authored'):
  chk=scene(kind);data=mpq(chk);name='eud105-drop-'+kind+'.scx';(a.output_dir/name).write_bytes(data)
  rows.append(dict(kind=kind,file=name,sha256=hashlib.sha256(data).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True))
 (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
