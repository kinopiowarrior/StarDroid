#!/usr/bin/env python3
"""CC0 authored Images.dat SelectionCircle drawing-function fixture."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory
from create_ums_fixtures89 import chunk,action,condition,trigger,mpq
def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
 sec=base('Selection105 authored image renderer');sec['UNIx']=bytes([1])*228+sec['UNIx'][228:]
 # Change Marine's image drawing function before ordinary trigger creation.
 address=0x669e28+239;shift=(address&3)*8
 sec['TRIG']=trigger([condition(22)],[memory(address&~3,13<<shift,mask=255<<shift),action(44,location=1,group=0,unit=0,modifier=1)])
 data=mpq(b''.join(chunk(k,v)for k,v in sec.items()));name='selection105-image-modifier.scx';(a.output_dir/name).write_bytes(data)
 (a.output_dir/'fixtures.json').write_text(json.dumps([dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True)],indent=2)+'\n')
if __name__=='__main__':main()
