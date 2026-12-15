#!/usr/bin/env python3
"""Generate a short, naturally depleted observer replay fixture (CC0)."""
from pathlib import Path
import argparse,struct,subprocess
from create_ums_fixtures89 import chunk,strings,unit,mpq

def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();out=a.output_dir.resolve();out.mkdir(parents=True,exist_ok=True)
 subprocess.run(['python3',str(Path(__file__).with_name('create_observer159.py')),str(out)],check=True)
 subprocess.run(['python3',str(Path(__file__).with_name('create_ums_fixtures89.py')),'--output-dir',str(out)],check=True)
 size=128;sections={'VER ':struct.pack('<H',205),'TYPE':b'RAWB','DIM ':struct.pack('<HH',size,size),'ERA ':struct.pack('<H',5),'OWNR':bytes([6,6]+[0]*9+[7]),'SIDE':bytes([1]*11+[7]),'STR ':strings(['Observer finite161','CC0 short finite-resource replay regression;128 minerals per field.']),'SPRP':struct.pack('<HH',1,2),'FORC':bytes(20),'VCOD':bytes(1040),'MTXM':struct.pack('<H',58)*(size*size),'THG2':b'','MASK':bytes([255])*(size*size),'COLR':bytes(range(8)),'UPRP':bytes(1280),'TRIG':b''};units=[]
 def add(kind,owner,x,y,resources=0):
  b=bytearray(unit(kind,owner,x,y,len(units)+1))
  if resources:struct.pack_into('<H',b,14,30);struct.pack_into('<I',b,20,resources)
  units.append(bytes(b))
 for owner,(x,y) in enumerate([(512,512),(3584,3584)]):
  add(214,owner,x,y);side=-1 if x<2048 else 1
  for row in range(7):add(176,11,x+side*224,y-168+row*56,128)
  add(188,11,x+side*96,y+288,5000)
 sections['UNIT']=b''.join(units)
 (out/'observer-finite161.scx').write_bytes(mpq(b''.join(chunk(k,v)for k,v in sections.items())))
if __name__=='__main__':main()
