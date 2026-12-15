#!/usr/bin/env python3
"""Original CC0 map-object pickup cases; retains the earlier CTF fixtures."""
from pathlib import Path
import argparse, hashlib, json
from create_ctf105 import make as ctf
from create_eud_vm95 import base
from create_ums_fixtures89 import unit, chunk, mpq

TYPES = [128, 129, *range(216, 228)]
def make(kind):
    sec = base('Common powerup111 ' + str(kind))
    # One human worker, a stationary object and a distant second human worker.
    # Zero resources and no resource award triggers: these objects are cargo,
    # not free minerals/gas simply because their artwork resembles resources.
    sec['UNIT'] = b''.join([unit(7,0,256,512,1), unit(kind,0,768,512,2), unit(7,1,1536,1536,3)])
    sec['FORC'] = bytes([0,1,0,0,0,0,0,0])+bytes(12)
    sec['TRIG'] = b''
    return mpq(b''.join(chunk(k,v) for k,v in sec.items()))

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args()
    a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for name,data in [*(('ctf105-'+('eud' if eud else 'ums')+'.scx',ctf(eud)) for eud in (False,True)),*((f'powerup111-{kind}.scx',make(kind)) for kind in TYPES)]:
        (a.output_dir/name).write_bytes(data)
        rows.append(dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
