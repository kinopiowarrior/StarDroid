#!/usr/bin/env python3
"""Original CC0 fixture: live STR edits immediately precede text/transmission."""
from pathlib import Path
import argparse, hashlib, json, struct
from create_eud_vm95 import base, memory, STR
from create_ums_fixtures89 import chunk, action, condition, trigger, mpq

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    sec=base('EUD text96 original regression');raw=bytearray(sec['STR ']);raw+=bytes(256-len(raw));raw+=b'Before\nOld\0'+bytes(32)
    struct.pack_into('<H',raw,2,256);sec['STR ']=bytes(raw)
    updated=b'\x03Live\r\nNew\0';updated+=bytes((-len(updated))%4)
    writes=[memory(STR+256+i,int.from_bytes(updated[i:i+4],'little')) for i in range(0,len(updated),4)]
    sec['TRIG']=trigger([condition(22)],writes+[action(9,text=1),action(7,text=1,location=1,time=1000,value=9000,unit=0,modifier=7)])
    chk=b''.join(chunk(k,v) for k,v in sec.items());archive=mpq(chk);name='eud96-text-refresh.scx';(a.output_dir/name).write_bytes(archive)
    print(json.dumps({'file':name,'sha256':hashlib.sha256(archive).hexdigest(),'license':'CC0-1.0','original':True}))
    sec['TRIG']=trigger([condition(22)],[action(3)])
    archive=mpq(b''.join(chunk(k,v) for k,v in sec.items()));name='eud96-chat-ordinary.scx';(a.output_dir/name).write_bytes(archive)
    print(json.dumps({'file':name,'sha256':hashlib.sha256(archive).hexdigest(),'license':'CC0-1.0','original':True}))
    sec=base('EUD chat96 original regression');sec['TRIG']=trigger([condition(22)],[memory(0x58a364,0,mask=0),action(3)])
    archive=mpq(b''.join(chunk(k,v) for k,v in sec.items()));name='eud96-chat.scx';(a.output_dir/name).write_bytes(archive)
    print(json.dumps({'file':name,'sha256':hashlib.sha256(archive).hexdigest(),'license':'CC0-1.0','original':True}))
if __name__=='__main__':main()
