#!/usr/bin/env python3
"""Create original CC0 mouse-capture/coordinate EUD regression maps."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory_condition,DEATH
from create_ums_fixtures89 import chunk,strings,condition,action,trigger,mpq

def scene(authored):
 sec=base('EUD mouse105 '+('authored' if authored else 'inert'))
 sec['STR ']=strings(['EUD mouse105','CC0-1.0 original pointer/capture regression.'])
 records=[trigger([memory_condition(DEATH,0,mask=0)],[action(3)],owners=(0,1))]
 if authored:
  records += [trigger([memory_condition(0x6cddc0,8,mask=0x2b),memory_condition(0x6cddc4,320),memory_condition(0x6cddc8,200)],[action(26,value=111,modifier=7),action(3)],owners=(0,1)),
              trigger([memory_condition(0x6cddc0,2,mask=0x2b)],[action(26,value=222,unit=1,modifier=7),action(3)],owners=(0,1))]
 sec['TRIG']=b''.join(records)
 return b''.join(chunk(k,v)for k,v in sec.items())
def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
 for authored in (False,True):
  chk=scene(authored);data=mpq(chk);name='eud105-mouse-'+('authored'if authored else'inert')+'.scx';(a.output_dir/name).write_bytes(data)
  rows.append(dict(file=name,sha256=hashlib.sha256(data).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True))
 (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
