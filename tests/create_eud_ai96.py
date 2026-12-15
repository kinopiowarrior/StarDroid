#!/usr/bin/env python3
"""Original CC0 fixture: replacement AI bytecode runs through native AI."""
from pathlib import Path
import argparse, hashlib, json, struct
from create_eud_vm95 import base, memory, STR
from create_ums_fixtures89 import chunk, action, condition, trigger, mpq

def script(expansion=False):
    data=bytearray(struct.pack('<I',16)+bytes([82,2,12,0,82,36,0,0,82,36,0,0]))
    for name,pc in ((b'E96A',4),(b'+Vi0',12),(b'EnBk',12)):
        data+=struct.pack('<4sI',name,pc)+(b'' if expansion else bytes(8))
    data+=bytes(8 if expansion else 16)
    return bytes(data)

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    sec=base('EUD AI96 original regression');raw=bytearray(sec['STR ']);raw+=bytes(512-len(raw));raw+=script();raw+=bytes(768-len(raw));raw+=script(True);sec['STR ']=bytes(raw)
    sec['TRIG']=trigger([condition(22)],[memory(0x68c104,STR+512),memory(0x68c108,STR+768),action(15,value=int.from_bytes(b'E96A','little'))])
    chk=b''.join(chunk(k,v) for k,v in sec.items());archive=mpq(chk);name='eud96-ai-payload.scx';(a.output_dir/name).write_bytes(archive)
    print(json.dumps({'file':name,'sha256':hashlib.sha256(archive).hexdigest(),'license':'CC0-1.0','original':True}))
if __name__=='__main__':main()
