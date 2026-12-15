#!/usr/bin/env python3
"""Original CC0 triggers exercising the bounded eudplib64 resource ABI.

The optional header JSON is exported from caller-owned GRP assets by the native
probe. Only resource metadata is embedded; no game artwork is distributed.
"""
from pathlib import Path
import argparse, hashlib, json, struct
from create_eud_vm95 import base, memory, memory_condition, DEATH, STR
from create_ums_fixtures89 import chunk, action, condition, trigger, mpq

def write_map(path, sec):
    blob=mpq(b''.join(chunk(k,v) for k,v in sec.items()))
    path.write_bytes(blob)
    return {'file':path.name,'sha256':hashlib.sha256(blob).hexdigest()}

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);p.add_argument('--headers',type=Path);a=p.parse_args()
    a.output_dir.mkdir(parents=True,exist_ok=True)
    sec=base('Wireframe109 original regression')
    sec['STR ']+=bytes(1024-len(sec['STR ']))
    sec['TRIG']=trigger([memory_condition(DEATH,0,mask=0)],[action(3)])
    rows=[write_map(a.output_dir/'wireframe109-inert.scx',sec)]
    if a.headers:
        headers=json.loads(a.headers.read_text());initial=[];remap=[];restore=[]
        ai=bytearray(84);struct.pack_into('<I',ai,0,64);ai[4:7]=bytes([39,40,0]);message=b'AI wireframe109\0';ai[7:7+len(message)]=message;ai[40]=36;struct.pack_into('<II',ai,64,int.from_bytes(b'D109','little'),4)
        raw=bytearray(sec['STR ']);raw[512:512+len(ai)]=ai;sec['STR ']=bytes(raw)
        for resource in headers:
            address=resource['base']+4
            initial += [memory(address+i*4,value) for i,value in enumerate(resource['copyWords'])]
            for i,(value,mask) in enumerate(resource['remapWords']):remap.append(memory(address+i*4,value,mask=mask))
            for i,(value,mask) in enumerate(resource['restoreWords']):restore.append(memory(address+i*4,value,mask=mask))
        triggers=[trigger([condition(22)],initial[i:i+64]) for i in range(0,len(initial),64)]
        triggers.append(trigger([condition(22)],[memory(0x68c104,STR+512),action(15,value=int.from_bytes(b'D109','little'))]))
        triggers.append(trigger([memory_condition(0x57f23c,24,0)],remap))
        triggers.append(trigger([memory_condition(0x57f23c,48,0)],restore))
        sec['TRIG']=b''.join(triggers);rows.append(write_map(a.output_dir/'wireframe109-authored.scx',sec))
    (a.output_dir/'fixtures109.json').write_text(json.dumps(rows,indent=2)+'\n')
    print(json.dumps(rows))
if __name__=='__main__':main()
