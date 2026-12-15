#!/usr/bin/env python3
"""Original CC0 fixtures for native MoveLocation/MoveUnit operand widths."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory,DEATH
from create_ums_fixtures89 import chunk,unit,action,condition,trigger,mpq
def make(eud):
 sec=base('Location105 '+('EUD'if eud else'UMS')+' operand widths');sec['UNIx']=bytes([1])*228+sec['UNIx'][228:]
 sec['UNIT']=unit(0,0,256,256,1)+unit(0,1,640,512,2)+unit(195,0,800,256,3)
 locations=bytearray(sec['MRGN'])
 for index,box in [(2,(600,600,632,632)),(3,(420,320,420,320)),(4,(64,64,96,96)),(64,(0,0,2048,2048))]:struct.pack_into('<4IHH',locations,(index-1)*20,*box,0,0)
 sec['MRGN']=bytes(locations)
 actions=[]
 if eud:actions=[memory(DEATH+48*100,0x12345678),memory(DEATH+48*100,0xabcdef01,mask=0xf0ff00ff)]
 actions += [action(38,location=0xffffff40,group=0,value=2,unit=195),action(39,location=0xffffff40,group=0,value=0xffffff03,unit=195,modifier=1),action(38,location=0xffffff40,group=0,value=4,unit=195)]
 sec['TRIG']=trigger([condition(22)],actions)
 return mpq(b''.join(chunk(k,v)for k,v in sec.items()))
def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
 for eud in [False,True]:
  name='location105-'+('eud'if eud else'ums')+'.scx';data=make(eud);(a.output_dir/name).write_bytes(data);rows.append(dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True))
 (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
