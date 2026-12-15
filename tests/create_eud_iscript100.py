#!/usr/bin/env python3
"""CC0 regression: periodic standalone flingies through map-authored iscript."""
from pathlib import Path
import argparse,struct,hashlib,json
from create_eud_vm95 import base,memory
from create_ums_fixtures89 import chunk,action,condition,trigger,mpq

def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 sec=base('EUD standalone flingy and cursor100');index,header,parent,code,death,spawn=48000,54000,54100,55000,55052,55100
 catalog=b''.join(struct.pack('<HH',i,parent if i==900 else header) for i in range(1024))+b'\xff\xff'
 patches={0:struct.pack('<I',index),index:catalog,header:b'SCPE'+struct.pack('<IHH',0,code,death),parent:b'SCPE'+struct.pack('<IHH',0,spawn,death),code:bytes([5,3,7])+struct.pack('<H',code),death:bytes([5,2,22]),spawn:bytes([0x12,0,0,0x2d,5,100,7])+struct.pack('<H',spawn)}
 actions=[]
 for start,data in patches.items():
  for at in range(0,len(data),4):
   part=data[at:at+4];actions.append(memory(0x75000000+start+at,int.from_bytes(part,'little'),mask=(1<<(8*len(part)))-1))
 # Marine's image uses new script900; flingy0 uses its own sprite, common loop.
 actions.extend([memory(0x66ec48+239*4,900),memory(0x6c9ef8,8*256),memory(0x6c9858,1,mask=255)])
 rows=[trigger([condition(22)],actions[n:n+60]) for n in range(0,len(actions),60)]
 rows.append(trigger([condition(22)],[action(44,location=1,group=0,unit=0,modifier=1)]));sec['TRIG']=b''.join(rows)
 archive=mpq(b''.join(chunk(k,v) for k,v in sec.items()));name='eud100-standalone-flingy.scx';(a.output_dir/name).write_bytes(archive)
 print(json.dumps(dict(file=name,sha256=hashlib.sha256(archive).hexdigest(),license='CC0-1.0',original=True)))
if __name__=='__main__':main()
