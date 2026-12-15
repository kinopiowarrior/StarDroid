#!/usr/bin/env python3
"""CC0 map with authored stock replay callbacks on a Marine's command card.

Live play deliberately shows three disabled replay controls. The host test also
records this unchanged map and exercises its callback semantics in playback.
Build105 exposes authored playback rows with a Map controls panel toggle.
"""
from pathlib import Path
import argparse,struct
from create_eud_save95 import make,memory
from create_ums_fixtures89 import chunk,condition,trigger,mpq

def scenario100():
    source=make();sections={};at=0
    while at<len(source):
        tag=source[at:at+4].decode('ascii');size=struct.unpack_from('<I',source,at+4)[0]
        sections[tag]=source[at+8:at+8+size];at+=8+size
    strings=bytearray(sections['STR ']);title_at=struct.unpack_from('<H',strings,2)[0]
    title_end=strings.index(0,title_at);title=b'Replay Controls Regression'
    assert len(title)<=title_end-title_at
    strings[title_at:title_end+1]=title+bytes(title_end-title_at+1-len(title))
    sections['STR ']=bytes(strings)
    pointer=0x191943c8+len(sections['STR '])-1024
    rows=[(7,386,0x4deac0,0x4df2c0),(8,389,0x4deb40,0x4df300),(9,388,0x4deaf0,0x4df260)]
    writes=[memory(0x5187e8,3),memory(0x5187ec,pointer)]
    for index,(slot,icon,requirement,action) in enumerate(rows):
        raw=struct.pack('<HHIIHHHH',slot,icon,requirement,action,0,0,0,0)
        for offset in range(0,20,4):writes.append(memory(pointer+20*index+offset,struct.unpack_from('<I',raw,offset)[0]))
    sections['TRIG']=trigger([condition(22)],writes)
    return b''.join(chunk(tag,value)for tag,value in sections.items())

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=Path);a=p.parse_args()
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_bytes(mpq(scenario100()));print(a.output)
