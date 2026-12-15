#!/usr/bin/env python3
"""CC0 ordinary two-start maps for natural AI-versus-AI observation.

All maps use the same known walkable stock tile, normal resource quantities,
no triggers, no preplaced army and no modified unit data. Layout diversity is
base distance/resource orientation, not a claim of cliff/island coverage.
"""
from pathlib import Path
import argparse, hashlib, json, struct
from create_ums_fixtures89 import chunk, strings, unit, mpq

LAYOUTS = {
 'diagonal': ([(512,512),(3584,3584)], [(512,2048),(2048,512),(3584,2048),(2048,3584),(1536,1536),(2560,2560)]),
 'across': ([(512,2048),(3584,2048)], [(768,768),(768,3328),(3328,768),(3328,3328)]),
 'near': ([(1024,1024),(3072,3072)], [(768,2816),(2816,768),(512,512),(3584,3584)]),
}

def scenario(name):
 starts, expansions = LAYOUTS[name]
 size = 128
 sections = {'VER ':struct.pack('<H',205),'TYPE':b'RAWB','DIM ':struct.pack('<HH',size,size),
   'ERA ':struct.pack('<H',5),'OWNR':bytes([6,6]+[0]*9+[7]),'SIDE':bytes([1]*11+[7]),
   'STR ':strings(['AI duel161 '+name,'CC0 authored natural AI match fixture.']),
   'SPRP':struct.pack('<HH',1,2),'FORC':bytes(20),'VCOD':bytes(1040),
   'MTXM':struct.pack('<H',58)*(size*size),'THG2':b'','MASK':bytes([255])*(size*size),
   'COLR':bytes(range(8)),'UPRP':bytes(1280),'TRIG':b''}
 records=[]
 def add(kind,owner,x,y,resources=0):
  b=bytearray(unit(kind,owner,x,y,len(records)+1))
  if resources:struct.pack_into('<H',b,14,30);struct.pack_into('<I',b,20,resources)
  records.append(bytes(b))
 for owner,(x,y) in enumerate(starts):add(214,owner,x,y)
 for index,(x,y) in enumerate(starts+expansions):
  side=-1 if x<2048 else 1
  fields=8 if index<2 else 6
  for row in range(fields):add(176,11,x+side*224,y-(fields-1)*28+row*56,1500)
  add(188,11,x+side*96,y+288,5000)
 sections['UNIT']=b''.join(records)
 return b''.join(chunk(k,v)for k,v in sections.items())

def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 rows=[]
 for name in LAYOUTS:
  path=a.output_dir/('duel161-'+name+'.scx');data=mpq(scenario(name));path.write_bytes(data)
  rows.append(dict(name=name,file=path.name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',mineralField=1500,geyser=5000))
 (a.output_dir/'fixtures161.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
