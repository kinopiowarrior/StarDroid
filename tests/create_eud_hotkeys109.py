#!/usr/bin/env python3
"""Original CC0 authored control-group memory and omitted-write control."""
from pathlib import Path
import argparse, hashlib, json, struct
from create_eud_vm95 import base, memory, memory_condition
from create_ums_fixtures89 import chunk, action, condition, trigger, unit, mpq, strings
def scene(enabled):
    s=base('EUD109 manual hotkey'+('' if enabled else ' control'))
    s['STR ']=strings(['EUD109 manual hotkey','CC0-1.0. An authored EUD assigns the first Marine to control group1. Ordinary group recall and Move packets move it; the omitted-write control stays still.'])
    d=bytearray(s['UNIx']);d[:228]=bytes([1])*228;s['UNIx']=bytes(d)
    s['UNIT']=unit(0,0,256,256,1)+unit(0,0,256,384,2)+unit(0,0,384,384,3)+unit(111,0,640,512,4)+unit(0,1,768,768,5)
    t=[trigger([condition(22)],[memory(0x6509a0,0),action(3)])]
    if enabled:t.append(trigger([memory_condition(0x57f23c,8)],[memory(0x57fe90,0x801)]))
    packet=bytes([19,1,1])+struct.pack('<BHHHHBB',21,448,256,0,228,6,0)
    writes=[memory(0x654880+i,int.from_bytes(packet[i:i+4],'little'),mask=(1<<(8*len(packet[i:i+4])))-1)for i in range(0,len(packet),4)]
    t.append(trigger([memory_condition(0x57f23c,16)],writes+[memory(0x654aa0,len(packet))]))
    s['TRIG']=b''.join(t);return mpq(b''.join(chunk(k,v)for k,v in s.items()))
def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',required=True,type=Path);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for enabled in (True,False):
        name='eud-hotkeys109'+(''if enabled else'-control')+'.scx';b=scene(enabled);(a.output_dir/name).write_bytes(b);rows.append(dict(file=name,sha256=hashlib.sha256(b).hexdigest(),license='CC0-1.0',original=True,positive=enabled))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
