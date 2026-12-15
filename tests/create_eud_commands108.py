#!/usr/bin/env python3
"""Original CC0 training/merge queue fixtures; no third-party map is read."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,condition,trigger,unit,mpq,strings
from create_eud_commands105 import scene as retained_scene

def selection(ids):
    return bytes([9,len(ids)])+b''.join(struct.pack('<H',i) for i in ids)

def classic(index):
    # Initial allocation takes slot0, then the reversed classic free list.
    return 0x800 | (1 if index==0 else 1701-index)

def scene(authored):
    sec=base('EUD108 authored training and merges')
    sec['STR ']=strings(['EUD108 authored training and merges','CC0-1.0. Right-click once to train a Marine and merge both Templar pairs.'])
    sec['PUNI']=bytes([1])*5700
    defaults=bytearray(sec['UNIx']);defaults[:228]=bytes([1])*228;sec['UNIx']=bytes(defaults)
    units=[]
    for owner in range(2):
        dx=owner*1024
        for typ,x,y in ((106,192,192),(111,448,192),(67,256,512),(67,288,512),(61,512,512),(61,544,512),(156,768,192)):
            units.append(unit(typ,owner,x+dx,y,len(units)+1))
    sec['UNIT']=b''.join(units)
    scripts=[trigger([memory_condition(0x57f23c,0,comparison=0)],[memory(0x6509a0,0),action(3)])]
    scripts.append(trigger([condition(22)],[action(26,value=1000,unit=0,modifier=7),action(26,value=1000,unit=1,modifier=7)],owners=(0,1)))
    if authored:
        for owner in range(2):
            off=owner*7
            packet=selection([classic(off+1)])+bytes([31,0,0])
            packet+=selection([classic(off+2),classic(off+3)])+bytes([42])
            packet+=selection([classic(off+4),classic(off+5)])+bytes([90])
            writes=[]
            for at in range(0,len(packet),4):
                part=packet[at:at+4]
                writes.append(memory(0x654880+at,int.from_bytes(part,'little'),mask=(1<<(8*len(part)))-1))
            scripts.append(trigger([memory_condition(0x6cddc0,8,mask=0x2b)],writes+[memory(0x654aa0,len(packet))],owners=(owner,)))
    sec['TRIG']=b''.join(scripts)
    return b''.join(chunk(tag,data) for tag,data in sec.items())

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for name,chk,deliver in [('eud108-production-inert.scx',scene(False),False),('eud108-production-authored.scx',scene(True),True),*[(f'eud105-commands-{name}.scx',retained_scene(authored,resume),False) for name,authored,resume in [('inert',False,False),('authored',True,False),('resume',True,True)]]]:
        raw=mpq(chk);(a.output_dir/name).write_bytes(raw);rows.append(dict(file=name,sha256=hashlib.sha256(raw).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True,deliver=deliver))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
