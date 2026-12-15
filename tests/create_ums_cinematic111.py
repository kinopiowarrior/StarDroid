#!/usr/bin/env python3
"""Original CC0 ordinary-UMS cinematic scenarios; no game assets read."""
import argparse, hashlib, json, struct
from pathlib import Path
from create_ums_fixtures89 import scenario, chunk, action, condition, trigger, strings, mpq

def make(kind):
    raw=scenario('settings');sections={};p=0
    while p<len(raw):
        name=raw[p:p+4].decode('ascii');size=struct.unpack_from('<I',raw,p+4)[0]
        sections[name]=raw[p+8:p+8+size];p+=8+size
    sections['STR ']=strings(['Cinematic Escape111','Original CC0 regression fixture.',
        'Defenders','Waves','Rescue','Unused','Before cinematic skip','Skipped future line','After cinematic skip'])
    sections['MBRF']=b''
    start=[] if kind=='unpaused' else [action(5)]
    if kind in ('locked','unlock'):start.append(action(58))
    if kind=='unlock':start += [action(4,time=126),action(59)]
    start += [action(9,text=7),action(7,location=1,text=7,time=10000,value=10000,unit=0,modifier=7),
        action(9,text=8),action(4,time=5000),action(45,unit=222,value=1,modifier=7),
        action(44,location=1,unit=0,modifier=1),action(3)]
    rows=[trigger([condition(15,unit=222,count=0,comparison=10)],start)]
    # Idle when Escape is pressed; must not inherit the active trigger's skip.
    rows.append(trigger([condition(15,unit=222,count=1,comparison=10)],
        [action(9,text=9),action(4,time=420),action(45,unit=224,value=1,modifier=7)]))
    # A second owner has an independent shared wait, never cleared by P1 skip.
    rows.append(trigger([condition(22)],[action(4,time=30000),action(45,unit=225,value=1,modifier=7)],owners=(6,)))
    if kind=='shared':
        rows.insert(1,trigger([condition(22)],[action(58),action(4,time=21000),action(45,unit=223,value=1,modifier=7)]))
    sections['TRIG']=b''.join(rows)
    return mpq(b''.join(chunk(k,v) for k,v in sections.items()))

def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    rows=[]
    for kind in ('skip','locked','unlock','unpaused','shared'):
        data=make(kind);path=a.output_dir/('ums-cinematic111-'+kind+'.scx');path.write_bytes(data)
        rows.append(dict(file=path.name,sha256=hashlib.sha256(data).hexdigest(),bytes=len(data),license='CC0-1.0'))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
    print(json.dumps(rows))
if __name__=='__main__':main()
