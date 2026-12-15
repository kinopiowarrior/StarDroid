#!/usr/bin/env python3
"""Original CC0 recovery scenes: unsupported operations followed by working triggers."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base,memory,memory_condition,CP,TRIG,DEATH
from create_ums_fixtures89 import chunk,condition,action,trigger,mpq

def marker(index):return action(45,group=0,unit=index,value=1,modifier=8)
def scene(kind):
    s=base('EUD recovery109 '+kind)
    always=[condition(22)]
    preserve=action(3)
    if kind=='recover':
        # Valid original opcodes are rewritten by the map, exactly as EUD payloads do.
        ts=[trigger(always,[memory(TRIG+3*2408+20,99<<24,mask=0xff000000),
                            memory(TRIG+4*2408+352,99<<16,mask=0xff0000),preserve]),
            trigger([memory_condition(0x12345678,1)],[marker(130),preserve]),
            trigger(always,[memory(0x12345678,1),memory(0x12345678,2,8),memory(0x12345678,3,9),marker(120),preserve]),
            trigger(always,[marker(131),preserve]),
            trigger(always,[action(3),marker(121),preserve]),
            trigger(always,[memory(CP,0xffff1571),action(4,time=1),marker(122),preserve]),
            trigger([condition(6)],[marker(132),preserve]),
            trigger(always,[memory(CP,0),marker(123),preserve])]
    elif kind=='packed':ts=[trigger(always,[memory(0x669e28,0x0000ff01),marker(120)])]
    elif kind=='shadow':ts=[trigger(always,[memory(0x57f23c,999),marker(120)])]
    elif kind=='graphics':ts=[trigger(always,[memory(0x71000000,0xffffffff),marker(120)])]
    else:ts=[trigger([memory_condition(DEATH,0,mask=0)],[preserve])]
    s['TRIG']=b''.join(ts)
    return mpq(b''.join(chunk(k,v) for k,v in s.items()))
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    for kind in ('recover','control','packed','shadow','graphics'):
        f=a.output_dir/('eud-recovery109-'+kind+'.scx');f.write_bytes(scene(kind));print(json.dumps(dict(file=str(f),sha256=hashlib.sha256(f.read_bytes()).hexdigest(),license='CC0-1.0',original=True)))
if __name__=='__main__':main()
