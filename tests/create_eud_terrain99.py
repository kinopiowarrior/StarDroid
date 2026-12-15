#!/usr/bin/env python3
"""Original CC0 terrain ABI fixture plus retained original EUD regression maps."""
from pathlib import Path
import argparse, hashlib, json, struct, subprocess, sys
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import chunk, action, condition, trigger, mpq

def main():
 p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();out=a.output_dir.resolve();out.mkdir(parents=True,exist_ok=True)
 subprocess.run([sys.executable,str(Path(__file__).with_name('create_eud_vm95.py')),'--output-dir',str(out)],check=True,stdout=subprocess.DEVNULL)
 sec=base('Terrain99 live VF4 and map-state regression')
 tile=20*64+20
 acts=[memory(0x72200000+i,0x00010001)for i in range(0,32,4)]
 acts += [memory(0x72300000+tile*2,0x8000,mask=65535),memory(0x72320000+tile*4,0x20010000,mask=0xffff0000)]
 sec['TRIG']=trigger([condition(22)],acts,owners=(0,))
 data=b''.join(chunk(k,v)for k,v in sec.items());archive=mpq(data)
 (out/'eud99-terrain-runtime.chk').write_bytes(data);(out/'eud99-terrain-runtime.scx').write_bytes(archive)
 print(json.dumps(dict(file='eud99-terrain-runtime.scx',sha256=hashlib.sha256(archive).hexdigest(),original=True,license='CC0-1.0')))
 sec=base('Terrain99 odd33x33 allocation regression');sec['DIM ']=struct.pack('<HH',33,33);sec['MTXM']=struct.pack('<H',58)*(33*33)
 sec['MASK']=bytes([255])*(33*33);sec['TRIG']=trigger([memory_condition(0x58a364,0,mask=0)],[action(3)],owners=(0,1))
 data=b''.join(chunk(k,v)for k,v in sec.items());archive=mpq(data)
 (out/'eud99-terrain-odd.chk').write_bytes(data);(out/'eud99-terrain-odd.scx').write_bytes(archive)
 print(json.dumps(dict(file='eud99-terrain-odd.scx',sha256=hashlib.sha256(archive).hexdigest(),original=True,license='CC0-1.0')))

if __name__=='__main__':main()
