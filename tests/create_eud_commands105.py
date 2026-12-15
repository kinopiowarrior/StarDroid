#!/usr/bin/env python3
"""Original CC0 authored command-buffer fixtures; no external map data is used."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,trigger,unit,mpq,strings

def scene(authored,resume=False):
    sec=base('EUD105 authored command buffer')
    sec['STR ']=strings(['EUD105 authored command buffer','CC0-1.0 original pointer to classic Select+Move regression.'])
    defaults=bytearray(sec['UNIx']);defaults[:228]=bytes([1])*228;sec['UNIx']=bytes(defaults)
    sec['UNIT']=unit(1,0,256,256,1)+unit(7,1,512,256,2)
    scripts=[trigger([memory_condition(0x57f23c,0,comparison=0)],[memory(0x6509a0,0),action(3)])]
    if authored:
        for owner,classic_id in ((0,0x0801),(1,0x0ea4)):
            payload=bytes([9,1])+struct.pack('<H',classic_id)+bytes([21])+struct.pack('<hhHHBB',768+owner*256,768,0,228,6,0)
            if resume:payload=payload[:4]+bytes([17,17,17])+payload[4:]
            writes=[]
            for offset in range(0,len(payload),4):
                part=payload[offset:offset+4]
                writes.append(memory(0x654880+offset,int.from_bytes(part,'little'),mask=(1<<(8*len(part)))-1))
            scripts.append(trigger([memory_condition(0x6cddc0,8,mask=0x2b)],writes+[memory(0x654aa0,len(payload)),memory(0x58f524+owner*4,105)],owners=(owner,)))
    sec['TRIG']=b''.join(scripts)
    return b''.join(chunk(tag,data)for tag,data in sec.items())

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for authored,resume in ((False,False),(True,False),(True,True)):
        chk=scene(authored,resume);raw=mpq(chk);name='eud105-commands-'+('resume'if resume else'authored'if authored else'inert')+'.scx';(a.output_dir/name).write_bytes(raw)
        rows.append(dict(file=name,sha256=hashlib.sha256(raw).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
