#!/usr/bin/env python3
"""CC0 generated ordinary two/eight-start observer validation maps."""
from pathlib import Path
import sys,struct
from create_ums_fixtures89 import chunk,strings,unit,mpq
out=Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
for count in (2,8):
 size=128
 positions=[(512,512),(3584,3584),(512,3584),(3584,512),(512,2048),(3584,2048),(2048,512),(2048,3584)]
 sections={'VER ':struct.pack('<H',205),'TYPE':b'RAWB','DIM ':struct.pack('<HH',size,size),'ERA ':struct.pack('<H',5),'OWNR':bytes([6]*count+[0]*(11-count)+[7]),'SIDE':bytes([1]*11+[7]),'STR ':strings(['Observer159 fixture','CC0 generated regression map.']),'SPRP':struct.pack('<HH',1,2),'FORC':bytes(20),'VCOD':bytes(1040),'MTXM':struct.pack('<H',58)*(size*size),'THG2':b'','MASK':bytes([255])*(size*size),'COLR':bytes(range(8)),'UPRP':bytes(1280),'TRIG':b''}
 units=[]
 def add(kind,owner,x,y,resources=0):
  b=bytearray(unit(kind,owner,x,y,len(units)+1))
  if resources:struct.pack_into('<H',b,14,30);struct.pack_into('<I',b,20,resources)
  units.append(bytes(b))
 for owner,(x,y) in enumerate(positions[:count]):
  add(214,owner,x,y)
  side=-1 if x<=2048 else 1
  for row in range(7):add(176,11,x+side*224,y-168+row*56,10000)
  add(188,11,x+side*96,y+288,10000)
 sections['UNIT']=b''.join(units)
 (out/f'observer159-{count}.scx').write_bytes(mpq(b''.join(chunk(k,v)for k,v in sections.items())))
