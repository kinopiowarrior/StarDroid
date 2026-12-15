#!/usr/bin/env python3
"""Original CC0 regression for fixed command cards under edited EUD requirements."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory
from create_ums_fixtures89 import chunk,unit,condition,action,trigger,mpq

def scene(authored):
 s=base('UMS111 stock command cards')
 s['OWNR']=bytes([6,5,0,0,0,0,0,0,0,0,0,7])
 s['PUNI']=bytes([1])*5700
 s['UNIx']=bytes([1])*228+bytes(4168-228)
 s['PTEx']=bytes([1])*(44*38)
 s['UNIT']=b''.join(unit(t,o,x,y,i+1)for i,(t,o,x,y)in enumerate([(63,0,512,512),(0,1,640,512),(67,0,896,512),(7,0,512,896),(64,0,768,896),(41,0,1024,896),(111,0,512,1280)]))
 ops=[action(26,group=0,value=1000,unit=0,modifier=7),action(26,group=0,value=1000,unit=1,modifier=7)]
 if authored:ops += [memory(0x51417c,63<<16,mask=0xffff0000),memory(0x514180,0xffff0000,mask=0xffff0000)]
 s['TRIG']=trigger([condition(22)],ops)
 return b''.join(chunk(k,v)for k,v in s.items())
def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
 for authored in (False,True):
  name='ums111-stockcards-'+('authored'if authored else'ordinary')+'.scx';b=mpq(scene(authored));(a.output_dir/name).write_bytes(b);rows.append(dict(file=name,sha256=hashlib.sha256(b).hexdigest(),license='CC0-1.0',regressionOnly=True))
 (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
