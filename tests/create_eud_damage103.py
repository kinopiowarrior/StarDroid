#!/usr/bin/env python3
"""Original CC0 map: authored damage-size table writes, retained across frames."""
from pathlib import Path
import argparse,json,hashlib
from create_eud_vm95 import base,memory
from create_ums_fixtures89 import chunk,trigger,condition,action,mpq
p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
s=base('Damage factors103')
s['TRIG']=trigger([condition(22)],[memory(0x515ba4,512),memory(0x515b84,0x12345678),action(3)])
b=mpq(b''.join(chunk(k,v) for k,v in s.items()));f=a.output_dir/'eud-damage103.scx';f.write_bytes(b)
print(json.dumps({'path':str(f),'sha256':hashlib.sha256(b).hexdigest(),'license':'CC0-1.0','original':True}))
