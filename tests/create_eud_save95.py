#!/usr/bin/env python3
"""Original CC0 EUD save/replay fixture, including an8MB mutable STR section."""
from pathlib import Path
import argparse, struct
from create_ums_fixtures89 import scenario, chunk, trigger, condition, action, mpq

def memory(address, value, modifier=7):
    return action(45, group=((address-0x58a364)&0xffffffff)//4, value=value, modifier=modifier)

def make():
    source=scenario('settings');sections={};at=0
    while at+8<=len(source):
        tag=source[at:at+4].decode('ascii');n=struct.unpack_from('<I',source,at+4)[0]
        sections[tag]=source[at+8:at+8+n];at+=8+n
    strings=sections['STR '];first=struct.unpack_from('<H',strings,2)[0]
    assert first%4==0
    sections['STR ']=strings+bytes(8*1024*1024-len(strings))
    # Protected maps in the unchanged corpus use 255 metadata for P9-P12.
    # Preserve those bytes through replay admission rather than clamping them.
    for tag in ('OWNR','SIDE'):
        sections[tag]=sections[tag][:8]+bytes([255])*4
    sections['TRIG']=b''.join([
        trigger([condition(22)],[memory(0x57f0f0,1,8),action(3)]),
        trigger([condition(15,group=(0x57f23c-0x58a364)//4&0xffffffff,count=64)],
                [memory(0x662350,500*256),memory(0x6c9ef8+9*4,3913),
                 memory(0x191943c8+first,int.from_bytes(b'LATE','little'))]),
        trigger([condition(15,group=(0x596a70-0x58a364)//4,count=65536,comparison=10)],
                [action(45,group=0,unit=227,value=1,modifier=8),action(3)])])
    return b''.join(chunk(tag,value)for tag,value in sections.items())

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=Path);a=p.parse_args()
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_bytes(mpq(make()));print(a.output)
