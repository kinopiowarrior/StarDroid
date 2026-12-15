#!/usr/bin/env python3
"""CC0 original fixture: replace iscript catalogue and run new native images."""
from pathlib import Path
import argparse,struct,hashlib,json
from create_eud_vm95 import base,memory
from create_ums_fixtures89 import chunk,action,condition,trigger,mpq

def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 sec=base('EUD mutable iscript98 original regression');index,header,code,death=48000,54000,55000,55052
 patches={0:struct.pack('<I',index),index:b''.join(struct.pack('<HH',i,header) for i in range(1024))+b'\xff\xff',header:b'SCPE'+struct.pack('<IHH',0,code,death),code:bytes([4,249,9,5,3,7])+struct.pack('<H',code),death:bytes([22])}
 actions=[]
 for start,data in patches.items():
  for at in range(0,len(data),4):
   part=data[at:at+4];actions.append(memory(0x75000000+start+at,int.from_bytes(part,'little'),mask=(1<<(8*len(part)))-1))
 rows=[trigger([condition(22)],actions[n:n+60]) for n in range(0,len(actions),60)]
 rows.append(trigger([condition(22)],[action(44,location=1,group=0,unit=0,modifier=1)]));sec['TRIG']=b''.join(rows)
 archive=mpq(b''.join(chunk(k,v) for k,v in sec.items()));name='eud98-iscript-payload.scx';(a.output_dir/name).write_bytes(archive)
 print(json.dumps(dict(file=name,sha256=hashlib.sha256(archive).hexdigest(),license='CC0-1.0',original=True)))
if __name__=='__main__':main()
