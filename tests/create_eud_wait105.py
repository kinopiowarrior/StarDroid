#!/usr/bin/env python3
"""Original CC0 fixtures: authored frame intervals consumed by real Wait actions."""
from pathlib import Path
import argparse, hashlib, json
from create_eud_vm95 import base, memory
from create_ums_fixtures89 import chunk, action, condition, trigger, mpq

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    rows=[]
    for name,actions in [
        ('speed',[memory(0x5124f0,25),action(45,group=0,unit=170,value=1,modifier=7),action(4,time=100),
                  action(45,group=0,unit=170,value=2,modifier=7),memory(0x5124f0,10),action(4,time=30),
                  action(45,group=0,unit=170,value=3,modifier=7),memory(0x5124f0,42),action(4,time=1008),
                  action(45,group=0,unit=170,value=4,modifier=7)]),
        ('pause',[memory(0x5124f0,25),action(5),action(4,time=100),action(6),action(45,group=0,unit=171,value=1,modifier=7)])]:
        sec=base('EUD105 Wait '+name);sec['TRIG']=trigger([condition(22)],actions)
        data=mpq(b''.join(chunk(k,v)for k,v in sec.items()));path=a.output_dir/('eud105-wait-'+name+'.scx');path.write_bytes(data)
        rows.append(dict(filename=path.name,sha256=hashlib.sha256(data).hexdigest(),license='CC0-1.0',original=True))
    print(json.dumps(rows))
if __name__=='__main__':main()
