#!/usr/bin/env python3
"""CC0 ordinary UMS scene for transformation/loss accounting."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base
from create_ums_fixtures89 import chunk,action,condition,trigger,unit,mpq,strings

def scene():
 s=base('UMS112 infestation accounting')
 s['STR ']=strings(['UMS112 infestation accounting','CC0-1.0. Stock Queen, damaged enemy Command Center, and ordinary Kill/Deaths trigger conditions. No EUD memory actions.'])
 owners=bytearray(s['OWNR']);owners[6]=5;s['OWNR']=bytes(owners)
 defaults=bytearray(s['UNIx']);defaults[:228]=bytes([1])*228;s['UNIx']=bytes(defaults)
 s['UNIT']=unit(45,0,256,256,1)+unit(106,6,448,256,2,hp=25)+unit(0,6,1600,1600,3)+unit(46,0,256,640,4)+unit(37,0,416,640,5)+unit(65,0,640,640,6)+unit(0,0,768,640,7)+unit(89,0,896,640,8)
 s['TRIG']=trigger([condition(5,group=0,unit=106,count=1),condition(15,group=6,unit=106,count=1)],[action(45,group=0,unit=227,value=1,modifier=7)])
 return mpq(b''.join(chunk(k,v)for k,v in s.items()))
def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 data=scene();path=a.output_dir/'ums-accounting112.scx';path.write_bytes(data)
 (a.output_dir/'fixtures.json').write_text(json.dumps(dict(file=path.name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True,eud=False),indent=2)+'\n')
if __name__=='__main__':main()
