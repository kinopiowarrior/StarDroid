#!/usr/bin/env python3
"""CC0 finite-resource endurance fixture, standard 1500-mineral fields/5000 gas."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_ai_teams115 import scenario
from create_ums_fixtures89 import chunk,mpq,strings

def finite160():
 src=scenario(4);out=bytearray();at=0
 while at<len(src):
  key=src[at:at+4];size=struct.unpack_from('<I',src,at+4)[0];data=bytearray(src[at+8:at+8+size]);at+=8+size
  if key==b'UNIT':
   for pos in range(0,len(data),36):
    kind=struct.unpack_from('<H',data,pos+8)[0]
    if kind in (176,177,178,188):struct.pack_into('<I',data,pos+20,5000 if kind==188 else 1500)
  if key==b'STR ':data=strings(['Finite mining160','Original CC0-1.0 regression map; ordinary finite resources.'])
  out.extend(chunk(key.decode(),data))
 return bytes(out)

def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.parent.mkdir(parents=True,exist_ok=True)
 data=mpq(finite160());a.output.write_bytes(data)
 a.output.with_suffix('.json').write_text(json.dumps(dict(file=a.output.name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',mineralField=1500,geyser=5000),indent=2)+'\n')
if __name__=='__main__':main()
