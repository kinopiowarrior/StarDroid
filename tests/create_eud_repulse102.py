#!/usr/bin/env python3
"""Original CC0 map: full-grid clear, unused bytes, padding and live pressure."""
from pathlib import Path
import argparse,hashlib,json,struct
from create_ums_fixtures89 import scenario,chunk,condition,action,trigger,strings,unit
from create_eud_archive101 import pack_files,epd

def make():
    raw=scenario('settings');sections={};at=0
    while at<len(raw):
        tag=raw[at:at+4].decode();n=struct.unpack_from('<I',raw,at+4)[0]
        sections[tag]=raw[at+8:at+8+n];at+=8+n
    sections['STR ']=strings(['Air Repulsion Grid102','CC0: clear the full virtual grid, retain unused and padding bytes, and apply live air pressure.',
        'Defenders','Waves','Rescue','Unused','Inspect the two flying units and their collision cells.','Waves defeated','Veteran Marine'])
    owners=bytearray(sections['OWNR']);owners[0]=owners[1]=6;owners[2:8]=bytes(6);sections['OWNR']=bytes(owners)
    sections['UNIT']=unit(8,0,120,120,1)+unit(8,0,128,120,2)+unit(8,1,360,360,3)
    # Match a compiler's complete DWORD fill, including the final partial grid
    # word and the modeled aligned allocation. This is ordinary trigger code.
    actions=[action(45,group=epd(0x76000000+at),value=0,modifier=7)for at in range(0,0x7240,4)]
    actions += [action(45,group=epd(address),value=value,modifier=7)for address,value in
        [(0x76000158,0x10),(0x760001b8,0x13579bdf),(0x76007238,0x55443322),(0x7600723c,0x99887766)]]
    conditions=[condition(15,group=epd(0x57f23c),count=2,comparison=10)]
    sections['TRIG']=b''.join(trigger(conditions,actions[i:i+64],owners=(0,))for i in range(0,len(actions),64))
    return b''.join(chunk(tag,data)for tag,data in sections.items())

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    path=a.output/'eud-repulse-grid102.scx';path.write_bytes(pack_files({'staredit\\scenario.chk':make()}))
    print(json.dumps({'fixture':str(path),'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'license':'CC0-1.0'}))
