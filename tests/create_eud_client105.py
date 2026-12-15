#!/usr/bin/env python3
"""Original CC0 fixtures for computer-owned single-client EUD code."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,trigger,unit,mpq,strings,condition

def scene(authored):
    sec=base('EUD105 solo client context')
    sec['OWNR']=bytes([6,6,0,0,0,0,0,5,0,0,0,7])
    sec['STR ']=strings(['EUD105 solo client context','CC0-1.0 original computer-owned local input regression.'])
    defaults=bytearray(sec['UNIx']);defaults[:228]=bytes([1])*228;sec['UNIx']=bytes(defaults)
    sec['UNIT']=unit(1,0,256,256,1)+unit(7,1,512,256,2)+unit(0,7,1400,1400,3)
    scripts=[trigger([condition(22)],[memory(0x6509a0,0),action(3)],owners=(7,))]
    if authored:
        scripts.append(trigger([condition(22)],[memory(0x6509b0,0x12345678),action(3)],owners=(7,)))
        payload=bytes([9,1])+struct.pack('<H',0x0801)+bytes([21])+struct.pack('<hhHHBB',768,768,0,228,6,0)
        writes=[]
        for offset in range(0,len(payload),4):
            part=payload[offset:offset+4];writes.append(memory(0x654880+offset,int.from_bytes(part,'little'),mask=(1<<(8*len(part)))-1))
        scripts.append(trigger([memory_condition(0x596a5c,1,mask=255),memory_condition(0x6cddc0,8,mask=0x2b),memory_condition(0x57f1b0,0),memory_condition(0x68c144,0),memory_condition(0x6509b0,0x12345678)],writes+[memory(0x654aa0,len(payload)),memory(0x62848c,88),memory(0x6284a8,96),memory(0x640b60,0x6f6c6f73),memory(0x58f524,105),memory(0x6509b0,7)],owners=(7,)))
    sec['TRIG']=b''.join(scripts)
    return b''.join(chunk(tag,data)for tag,data in sec.items())

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for authored in (False,True):
        chk=scene(authored);raw=mpq(chk);name='eud105-client-'+('authored'if authored else'inert')+'.scx';(a.output_dir/name).write_bytes(raw)
        rows.append(dict(file=name,sha256=hashlib.sha256(raw).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
