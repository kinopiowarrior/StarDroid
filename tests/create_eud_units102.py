#!/usr/bin/env python3
"""Original CC0 scene: destructive CUnit reader and raw status consumers."""
from pathlib import Path
import argparse,hashlib,json,subprocess,sys
from create_eud_vm95 import base,memory,memory_condition
from create_ums_fixtures89 import chunk,action,trigger,unit,mpq,strings

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True)
    a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    subprocess.run([sys.executable,Path(__file__).with_name('create_eud_dying101.py'),'--output-dir',a.output_dir],check=True)
    sec=base('EUD102 unit reader and status lab')
    sec['OWNR']=bytes([6,6,0,0,0,0,0,5,0,0,0,7])
    sec['STR ']=strings(['EUD102 unit reader and status lab',
        'The P8 Ghost survives a full subtract-and-restore memory reader. Raw status flags change later, then restore. Move the Marine normally. Native tests also verify detection, energy, lists, counters, saves and replays. Original CC0-1.0 scene.',
        'Unit reader restored successfully.', 'Raw unit-status edit applied.', 'Original unit flags restored.'])
    sec['UNIT']=unit(1,7,256,256,1)+unit(0,0,768,256,2)+unit(7,1,512,512,3)
    addr=0x59cca8+0x4c
    scripts=[trigger([memory_condition(0x57f23c,0,comparison=0)],[memory(0x6509a0,0),action(3)]),
        trigger([memory_condition(0x57f23c,8,comparison=0)],[memory(addr,0x307)])]
    # A real full-width bit reader, including order bits which temporarily
    # select Die and owner bits which cannot update native ownership/list links.
    for bit in range(31,-1,-1):
        v=1<<bit
        scripts.append(trigger([memory_condition(0x57f23c,8,comparison=0),memory_condition(0x58f524,0),memory_condition(addr,v,comparison=0)],
            [memory(addr,v,9),memory(0x58f520,v,8)]))
    scripts.extend([
        trigger([memory_condition(0x57f23c,8,comparison=0),memory_condition(0x58f520,0x307)],
            [memory(addr,0x307),memory(0x58f524,1),action(9,text=3)]),
        trigger([memory_condition(0x57f23c,16,comparison=0)],
            [memory(0x59cca8+0xdc,0x00a00900),memory(0x58f528,1),action(9,text=4)]),
        trigger([memory_condition(0x57f23c,80,comparison=0)],
            [memory(0x59cca8+0xdc,0x00130001),memory(0x58f52c,1),action(9,text=5)])])
    sec['TRIG']=b''.join(scripts)
    raw=mpq(b''.join(chunk(tag,data)for tag,data in sec.items()))
    out=a.output_dir/'eud102-unit-readers.scx';out.write_bytes(raw)
    print(json.dumps(dict(file=out.name,sha256=hashlib.sha256(raw).hexdigest(),license='CC0-1.0',original=True)))
if __name__=='__main__':main()
