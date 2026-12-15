#!/usr/bin/env python3
"""Original CC0 screen invalidation memory lifecycle fixtures."""
from pathlib import Path
import argparse,hashlib,json
from create_eud_vm95 import base,memory,memory_condition,DEATH
from create_ums_fixtures89 import chunk,strings,condition,action,trigger,mpq

def scene(kind):
    sec=base('EUD screen redraw '+kind+'103')
    sec['STR ']=strings(['EUD screen redraw '+kind+'103','CC0-1.0 regression. Dirty-screen memory reads exact bytes within a trigger pass and clears at the next deterministic simulation presentation boundary.'])
    if kind=='inert':records=[trigger([memory_condition(DEATH,0,mask=0)],[action(3)])]
    else:
        records=[
            trigger([memory_condition(0x6ceff8,1,comparison=0)],[memory(DEATH+48*105,1,8),action(3)]),
            trigger([condition(22)],[memory(0x6ceff8,0xa5010001),memory(0x6cf4a4,0x80ff0100),action(3)]),
            trigger([memory_condition(0x6ceff8,0xa5010001),memory_condition(0x6cf4a4,0x80ff0100)],
                    [memory(DEATH+48*106,1,8),action(3)]),
        ]
    sec['TRIG']=b''.join(records);return b''.join(chunk(k,v)for k,v in sec.items())
def main():
    p=argparse.ArgumentParser();p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True);rows=[]
    for kind in ('inert','cycle'):
        chk=scene(kind);data=mpq(chk);name='eud103-redraw-'+kind
        (a.output_dir/(name+'.chk')).write_bytes(chk);(a.output_dir/(name+'.scx')).write_bytes(data)
        rows.append(dict(kind=kind,file=name+'.scx',sha256=hashlib.sha256(data).hexdigest(),chkSha256=hashlib.sha256(chk).hexdigest(),license='CC0-1.0',original=True,positive=True))
    (a.output_dir/'fixtures.json').write_text(json.dumps(rows,indent=2)+'\n')
if __name__=='__main__':main()
