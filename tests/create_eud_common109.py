#!/usr/bin/env python3
"""Original CC0 infestation-result and omitted-write control scenes."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,condition,trigger,unit,mpq,strings

def scene(enabled):
 s=base('EUD109 infestation result'+(''if enabled else' control'))
 s['STR ']=strings(['EUD109 infestation result','CC0-1.0. An authored Queen order infests the damaged enemy Command Center. The changed DAT result produces a Barracks; the omitted-write control produces an Infested Command Center.'])
 owners=bytearray(s['OWNR']);owners[6]=5;s['OWNR']=bytes(owners)
 defaults=bytearray(s['UNIx']);defaults[:228]=bytes([1])*228;s['UNIx']=bytes(defaults)
 s['UNIT']=unit(45,0,256,256,1)+unit(106,6,448,256,2,hp=25)
 # Classic IDs: first allocation0x801, second0xea4. CastInfestation order27.
 packet=struct.pack('<BBH',9,1,0x801)+struct.pack('<BHHHHBB',21,448,256,0xea4,228,27,0)
 writes=[memory(0x654880+i,int.from_bytes(packet[i:i+4],'little'),mask=(1<<(8*len(packet[i:i+4])))-1)for i in range(0,len(packet),4)]
 init=[memory(0x6509a0,0),action(3)]
 t=[trigger([condition(22)],init)]
 if enabled:t.append(trigger([condition(22)],[memory(0x664980,111,mask=65535)]))
 t.append(trigger([memory_condition(0x57f23c,16,comparison=0)],writes+[memory(0x654aa0,len(packet))]))
 s['TRIG']=b''.join(t);return mpq(b''.join(chunk(k,v)for k,v in s.items()))
def alias_scene(enabled):
 s=base('EUD109 GRP alias'+(''if enabled else' control'));s['STR ']=strings(['EUD109 GRP alias','CC0-1.0. The middle Marine uses the Ghost GRP from an authored pointer alias. Earlier and later Marines keep the original asset.'])
 d=bytearray(s['UNIx']);d[:228]=bytes([1])*228;s['UNIx']=bytes(d)
 owners=bytearray(s['OWNR']);owners[6]=5;s['OWNR']=bytes(owners)
 s['UNIT']=unit(0,0,256,256,1)
 loc=bytearray(s['MRGN']);struct.pack_into('<4IHH',loc,20,368,240,400,272,0,0);struct.pack_into('<4IHH',loc,40,496,240,528,272,0,0);s['MRGN']=bytes(loc)
 t=[trigger([condition(22)],[memory(0x6509a0,0),action(3)])]
 src=0x51ced0+228*4;dest=0x51ced0+239*4;scratch=0x58a364+48*150
 def copy(frame,source,target):
  t.append(trigger([memory_condition(0x57f23c,frame)],[memory(target,0)]))
  for bit in range(32):
   t.append(trigger([memory_condition(0x57f23c,frame),memory_condition(source,1<<bit,mask=1<<bit)],[memory(target,1<<bit,modifier=8)]))
 copy(2,dest,scratch)
 if enabled:copy(16,src,dest)
 t.append(trigger([memory_condition(0x57f23c,32)],[action(44,location=2,group=0,unit=0,modifier=1)]))
 copy(64,scratch,dest)
 t.append(trigger([memory_condition(0x57f23c,96)],[action(44,location=3,group=0,unit=0,modifier=1)]))
 s['TRIG']=b''.join(t);return mpq(b''.join(chunk(k,v)for k,v in s.items()))
def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 rows=[]
 for enabled in (True,False):
  name='eud-common109'+(''if enabled else'-control')+'.scx';data=scene(enabled);(a.output_dir/name).write_bytes(data);rows.append(dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True,positive=enabled))
 for enabled in (True,False):
  name='eud-grp-alias109'+(''if enabled else'-control')+'.scx';data=alias_scene(enabled);(a.output_dir/name).write_bytes(data);rows.append(dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True,positive=enabled))
 (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
