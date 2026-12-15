#!/usr/bin/env python3
"""Original CC0 UMS match-option fixture with mixed casters, workers and minerals."""
from pathlib import Path
import argparse, struct
from create_ums_fixtures89 import scenario, chunk, unit, mpq
p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);a=p.parse_args()
base=scenario('settings');sections={};at=0
while at<len(base):
 tag=base[at:at+4].decode('ascii');size=struct.unpack_from('<I',base,at+4)[0];sections[tag]=base[at+8:at+8+size];at+=8+size
sections['OWNR']=bytes([6,6,0,0,0,0,0,0,0,0,0,7]);sections['SIDE']=bytes([2,2,1,1,1,1,1,1,1,1,1,7])
sections['UNIx']=bytes([1]*228+[0]*(4168-228));sections['PUNI']=bytes([1]*5700)
sections['PTEx']=bytes([1]*(12*44*2+44*2+12*44));sections['TRIG']=b''
placed=[(214,0,480,1344),(214,1,1536,1344),(67,0,608,608),(67,0,672,608),(67,0,736,608),(0,0,672,704),
        (63,0,608,800),(63,0,672,800),(9,0,768,800),(9,0,832,800),
        (1,1,1024,704),(67,1,1312,608),(67,1,1376,608),(67,1,1440,608),(0,1,1376,704),
        (106,0,480,1344),(7,0,416,1440),(7,0,448,1440),(7,0,480,1440),(7,0,512,1440),
        (176,11,320,1248),(176,11,320,1312),(176,11,320,1376),(176,11,320,1440),
        (176,11,1696,1248),(176,11,1696,1312),(176,11,1696,1376),(176,11,1696,1440)]
rows=[]
for index,item in enumerate(placed):
 row=bytearray(unit(*item,index+1))
 if item[0]==176:struct.pack_into('<H',row,14,2|4|8|16);struct.pack_into('<I',row,20,1500)
 rows.append(bytes(row))
sections['UNIT']=b''.join(rows);a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_bytes(mpq(b''.join(chunk(k,v) for k,v in sections.items())))
