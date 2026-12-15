#!/usr/bin/env python3
"""Original CC0-1.0 minimap palette, full-word bit-reader and rejection scenes."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base,memory,memory_condition,DEATH
from create_ums_fixtures89 import chunk,strings,unit,condition,action,trigger,mpq
ROOT=Path(__file__).resolve().parents[1]
def scene(kind):
    sec=base('EUD minimap '+kind+'101')
    sec['STR ']=strings(['EUD minimap '+kind+'101','Original CC0 regression. Twelve player dots cycle through raw palette colors; own units remain green and resources remain cyan.'])
    sec['OWNR']=bytes([6]+[5]*7+[0,0,0,7]);sec['COLR']=bytes([3,6,1,7,2,4,5,0])
    sec['UNIT']=b''.join(unit(0,p,256+(p%4)*384,256+(p//4)*384,p+1)for p in range(12))+unit(176,0,320,384,100)
    always=[condition(22)]
    if kind=='inert':records=[trigger([memory_condition(DEATH,0,mask=0)],[action(3)])]
    elif kind=='cycle':
        writes=[];adds=[]
        for p in range(12):
            at=0x581dd6+p;shift=8*(at&3)
            writes.append(memory(at&~3,(64+p)<<shift,mask=255<<shift))
            adds.append(memory(at&~3,1<<shift,8,mask=255<<shift))
        for owner in range(12):
            for shade in range(8):
                at=0x581d76+8*owner+shade;shift=8*(at&3)
                writes.append(memory(at&~3,(32+8*owner+shade)<<shift,mask=255<<shift))
                adds.append(memory(at&~3,1<<shift,8,mask=255<<shift))
        records=[trigger(always,writes[i:i+60])for i in range(0,len(writes),60)]
        records += [trigger(always,adds[i:i+60]+[action(3)])for i in range(0,len(adds),60)]
        records.append(trigger(always,[memory(DEATH+48*100,1,8),action(3)]))
        # Complete legacy destructive DWORD readers touch both supported
        # boundary words, including actual palette-prefix and static padding.
        for src in (0x581d74,0x581dd4,0x581de0):
            dst=DEATH+48*105
            records.append(trigger(always,[memory(dst,0),action(3)]))
            for bit in reversed(range(32)):
                records.append(trigger([memory_condition(src,1<<bit,comparison=0)],
                    [memory(src,1<<bit,9),memory(dst,1<<bit,8),action(3)]))
            for bit in reversed(range(32)):
                records.append(trigger([memory_condition(dst,1<<bit,comparison=0)],
                    [memory(dst,1<<bit,9),memory(src,1<<bit,8),action(3)]))
    elif kind=='bad-prefix':records=[trigger(always,[memory(0x581d74,1,8,mask=0xffff)])]
    elif kind=='bad-suffix':records=[trigger(always,[memory(0x581de0,0x10000,mask=0xffff0000),action(4,time=1000)])]
    else:raise ValueError(kind)
    sec['TRIG']=b''.join(records);return b''.join(chunk(k,v)for k,v in sec.items())
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,default=ROOT/'build-native/eud-minimap101/fixtures');a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for kind in ('inert','cycle','bad-prefix','bad-suffix'):
        chk=scene(kind);data=mpq(chk);name='eud101-minimap-'+kind
        (a.output_dir/(name+'.chk')).write_bytes(chk);(a.output_dir/(name+'.scx')).write_bytes(data)
        rows.append(dict(kind=kind,file=name+'.scx',sha256=hashlib.sha256(data).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n');print(json.dumps(rows))
if __name__=='__main__':main()
