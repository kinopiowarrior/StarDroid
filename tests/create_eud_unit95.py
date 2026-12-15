#!/usr/bin/env python3
"""Original CC0 EUD CUnit fixture; no external map or game asset is copied."""
import argparse, hashlib, json, struct
from pathlib import Path
from create_ums_fixtures89 import action, chunk, condition, mpq, scenario, trigger, unit

def memory(address, value, mask=None):
    result = bytearray(action(45, group=((address-0x58a364)//4)&0xffffffff, value=value, modifier=7))
    if mask is not None:
        struct.pack_into('<I', result, 0, mask)
        struct.pack_into('<H', result, 30, 0x4353)
    return bytes(result)

def create():
    original = scenario('settings'); sections=[]; at=0
    while at+8<=len(original):
        size=struct.unpack_from('<I',original,at+4)[0]
        tag=original[at:at+4].decode('ascii');body=original[at+8:at+8+size];at+=size+8
        if tag!='TRIG': sections.append(chunk(tag,body))
    p=0x59cca8
    scripts=[trigger([condition(22)],[memory(p+8,400*256+7), memory(p+0xa0,(250*256+3)<<16,0xffff0000),
                                     memory(p+0x54,0x01020304), action(45,group=0,unit=227,value=1,modifier=7)]),
             trigger([condition(15,group=(p+8-0x58a364)//4,count=400*256+7,comparison=10)],
                     [action(45,group=0,unit=226,value=1,modifier=8),action(3)])]
    return b''.join(sections)+chunk('TRIG',b''.join(scripts))

def owners(supply=True):
    original = scenario('settings'); sections=[]; at=0
    while at+8<=len(original):
        size=struct.unpack_from('<I',original,at+4)[0]
        tag=original[at:at+4].decode('ascii');body=original[at+8:at+8+size];at+=size+8
        if tag not in ('TRIG','UNIT'): sections.append(chunk(tag,body))
    records=[]
    if supply:
        for i,owner in enumerate([*range(96,108),*range(132,144),*range(168,180)]):
            record=bytearray(unit(106,owner,128+(i%6)*288,128+(i//6)*288,i+1,hp=0))
            struct.pack_into('<HH',record,12,28,3)
            records.append(bytes(record))
    scripts=trigger([condition(22)],[memory(0x57f0f0,500)])
    return b''.join(sections)+chunk('UNIT',b''.join(records))+chunk('TRIG',scripts)

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--output-dir',type=Path,required=True)
    args=parser.parse_args();args.output_dir.mkdir(parents=True,exist_ok=True)
    chk=create();archive=mpq(chk)
    (args.output_dir/'eud95-units.chk').write_bytes(chk);(args.output_dir/'eud95-units.scx').write_bytes(archive)
    print(json.dumps({'file':'eud95-units.scx','sha256':hashlib.sha256(archive).hexdigest(),'license':'CC0-1.0'}))
    for name,enabled in [('eud95-owner-base',False),('eud95-owners',True)]:
        chk=owners(enabled);archive=mpq(chk)
        (args.output_dir/(name+'.chk')).write_bytes(chk);(args.output_dir/(name+'.scx')).write_bytes(archive)
        print(json.dumps({'file':name+'.scx','sha256':hashlib.sha256(archive).hexdigest(),'license':'CC0-1.0'}))

if __name__=='__main__':main()
