#!/usr/bin/env python3
"""Create an original CC0 melee map for genuine111/Hard save migration."""
import argparse,hashlib,json,struct
from pathlib import Path
from create_ums_fixtures89 import scenario,chunk,unit,mpq

def main():
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 raw=scenario('settings');at=0;sections={}
 while at<len(raw):
  name=raw[at:at+4].decode('ascii');size=struct.unpack_from('<I',raw,at+4)[0];sections[name]=raw[at+8:at+8+size];at+=8+size
 sections['UNIT']=unit(214,0,384,384,1)+unit(214,6,1536,1536,2)
 sections['TRIG']=sections['MBRF']=b''
 data=mpq(b''.join(chunk(k,v)for k,v in sections.items()));a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_bytes(data)
 print(json.dumps(dict(file=str(a.output),sha256=hashlib.sha256(data).hexdigest(),bytes=len(data),license='CC0-1.0')))
if __name__=='__main__':main()
