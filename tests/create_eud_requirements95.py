#!/usr/bin/env python3
"""Original CC0 scenario: train a Marine at a Factory through DAT requirements."""
from pathlib import Path
import argparse, hashlib, json, struct
from create_ums_fixtures89 import action, chunk, condition, mpq, scenario, trigger, unit
from create_eud_unit95 import memory

def create():
    data=scenario('settings');parts=[];at=0
    while at+8<=len(data):
        n=struct.unpack_from('<I',data,at+4)[0];tag=data[at:at+4].decode();body=data[at+8:at+8+n];at+=8+n
        if tag not in ('UNIT','TRIG'):parts.append(chunk(tag,body))
    parts.append(chunk('UNIT',b''.join(unit(t,0,x,y,i+1)for i,(t,x,y)in enumerate([
        (113,512,512),(111,896,512),(106,1280,512),(7,512,1024)]))))
    # Marine program: FF02 Barracks becomes FF02 Factory. Other authored
    # requirements, ordinary permission checks and resource/supply costs remain.
    actions=[memory(0x51417c,113<<16,0xffff0000),memory(0x57f27c,1,255),
        memory(0x57f0f0,500),memory(0x57f120,500),action(45,group=0,unit=227,value=1,modifier=7)]
    parts.append(chunk('TRIG',trigger([condition(22)],actions)))
    return b''.join(parts)

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args()
    a.output_dir.mkdir(parents=True,exist_ok=True);chk=create();archive=mpq(chk)
    (a.output_dir/'eud95-requirements.chk').write_bytes(chk);(a.output_dir/'eud95-requirements.scx').write_bytes(archive)
    print(json.dumps(dict(file='eud95-requirements.scx',sha256=hashlib.sha256(archive).hexdigest(),license='CC0-1.0')))
if __name__=='__main__':main()
