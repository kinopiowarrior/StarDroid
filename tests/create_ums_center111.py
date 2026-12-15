#!/usr/bin/env python3
"""Original CC0 ordinary UMS camera/trigger fixtures; no game assets read."""
import argparse,hashlib,json,struct
from pathlib import Path
from create_ums_fixtures89 import scenario,chunk,action,condition,trigger,strings,mpq

def make(kind):
    raw=scenario('settings');sections={};at=0
    while at<len(raw):
        name=raw[at:at+4].decode('ascii');size=struct.unpack_from('<I',raw,at+4)[0]
        sections[name]=raw[at+8:at+8+size];at+=8+size
    sections['STR ']=strings(['Center View111','Original CC0 ordinary UMS scroll fixture.','Human','Computer','Rescue','Unused'])
    sections['MBRF']=b''
    locations=bytearray(sections['MRGN']);struct.pack_into('<4IHH',locations,20,1880,1880,1920,1920,0,0)
    struct.pack_into('<4IHH',locations,40,380,380,420,420,0,0);sections['MRGN']=bytes(locations)
    sequence=([action(5)] if kind=='paused' else [])+[action(10,location=2),action(45,unit=222,value=1,modifier=7)]
    if kind=='main':sequence += [action(10,location=3),action(45,unit=223,value=1,modifier=7)]
    rows=[]
    if kind=='shared':rows.append(trigger([condition(22)],[action(4,time=126),action(45,unit=224,value=1,modifier=7)]))
    rows.append(trigger([condition(22)],sequence))
    rows.append(trigger([condition(22)],[action(4,time=10000),action(45,unit=225,value=1,modifier=7)],owners=(6,)))
    sections['TRIG']=b''.join(rows)
    return mpq(b''.join(chunk(k,v)for k,v in sections.items()))
def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for kind in ('main','paused','shared'):
        data=make(kind);path=a.output_dir/('ums-center111-'+kind+'.scx');path.write_bytes(data)
        rows.append(dict(file=path.name,sha256=hashlib.sha256(data).hexdigest(),bytes=len(data),license='CC0-1.0'))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n');print(json.dumps(rows))
if __name__=='__main__':main()
