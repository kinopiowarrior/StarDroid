#!/usr/bin/env python3
"""CC0 ordinary UMS fixtures enumerating terrain IDs; no EUD triggers."""
from pathlib import Path
import argparse,json,struct,hashlib
from create_eud_vm95 import base
from create_ums_fixtures89 import chunk,mpq
p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
rows=[]
for era in range(8):
 sec=base('Terrain110 all IDs '+str(era));sec['DIM ']=struct.pack('<HH',256,128);sec['ERA ']=struct.pack('<H',era);sec['MTXM']=struct.pack('<32768H',*range(32768));sec['MASK']=bytes([255])*32768;sec['UNIT']=b'';sec['TRIG']=b'';sec['THG2']=b''
 data=mpq(b''.join(chunk(k,v) for k,v in sec.items()));name=f'terrain110-{era}.scx';(a.output_dir/name).write_bytes(data);rows.append(dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0'))
(a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
