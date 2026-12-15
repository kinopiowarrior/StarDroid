#!/usr/bin/env python3
"""Original CC0 fixtures for placement progress and indexed DAT dimensions."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory
from create_ums_fixtures89 import chunk,unit,action,condition,trigger,mpq

def make(kind):
    sec=base('EUD105 placement '+kind)
    sec['DIM ']=struct.pack('<HH',64,256)
    sec['MTXM']=struct.pack('<H',58)*(64*256)
    sec['MASK']=bytes([255])*(64*256)
    sec['UNIx']=bytes([1])*228+sec['UNIx'][228:]
    sec['UNIT']=unit(0,0,256,256,1)+unit(0,1,512,256,2)
    locations=bytearray(sec['MRGN'])
    struct.pack_into('<4IHH',locations,0,0,0,2048,8192,0,0)
    struct.pack_into('<4IHH',locations,20,1000,1000,1000,1000,0,0)
    sec['MRGN']=bytes(locations)
    actions=[]
    if kind=='inert':
        sec['UNIT']+=unit(47,11,752,6928,3)
        actions=[memory(0x6509a0,0),action(3)]
    else:
        if kind=='shrink':actions=[memory(0x661940,0x00010001),memory(0x661944,0)]
        elif kind=='grow':actions=[memory(0x661940,0x00140014),memory(0x661944,0x00130013)]
        actions += [action(44,location=2,group=0,unit=47,modifier=1),action(44,location=2,group=0,unit=47,modifier=1)]
    sec['TRIG']=trigger([condition(22)],actions)
    return mpq(b''.join(chunk(k,v)for k,v in sec.items()))

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for kind in ('inert','ums','shrink','grow'):
        name='eud105-placement-'+kind+'.scx';data=make(kind);(a.output_dir/name).write_bytes(data)
        rows.append(dict(file=name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
