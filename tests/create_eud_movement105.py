#!/usr/bin/env python3
"""Original CC0 regression for raw Flingy bytes and captured unit movement."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory,memory_condition,DEATH
from create_ums_fixtures89 import chunk,strings,condition,action,trigger,mpq

def scene(kind):
 sec=base('EUD movement '+kind+'105')
 sec['STR ']=strings(['EUD movement '+kind+'105','CC0-1.0 original raw movement and DAT refresh fixture.'])
 if kind=='inert':records=[trigger([memory_condition(DEATH,0,mask=0)],[action(3)])]
 else:
  # Marine uses Flingy78. Each new Marine captures the current raw byte;
  # the final table value is1, leaving all six cached movement modes distinct.
  modes=[0,1,2,3,128,255];loc=bytearray(sec['MRGN']);acts=[memory(0x6c9ef8+78*4,1024),memory(0x6c9c78+78*2,64,mask=65535),memory((0x6c9e20+78)&~3,32<<16,mask=0xff0000)]
  for i,mode in enumerate(modes):
   x=320+i*224;struct.pack_into('<4IHH',loc,(i+1)*20,x,640,x+64,704,0,0)
   acts.extend([memory(0x6c98a4,mode<<16,mask=0xff0000),action(44,location=i+2,group=0,unit=0,modifier=1)])
  acts.extend([memory(0x6c98a4,1<<16,mask=0xff0000),memory(0x6c9884,0x02020100),
   memory(0x6c9884,0x200,modifier=9)])
  # The borrowed byte is inspected by the next authored trigger, then restored.
  records=[trigger([condition(22)],acts),trigger([memory_condition(0x6c9884,0x0201ff00)],
   [memory(DEATH+48*127,105),memory(0x6c9884,0x200,modifier=8)])]
  sec['MRGN']=bytes(loc)
 sec['TRIG']=b''.join(records)
 return b''.join(chunk(k,v)for k,v in sec.items())

def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
 for kind in ('inert','authored'):
  chk=scene(kind);data=mpq(chk);name='eud105-movement-'+kind+'.scx';(a.output_dir/name).write_bytes(data)
  rows.append(dict(kind=kind,file=name,sha256=hashlib.sha256(data).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True))
 (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
