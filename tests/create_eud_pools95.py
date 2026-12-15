#!/usr/bin/env python3
"""CC0 fixture for the exact four historical euddraft unlimiter pools."""
from pathlib import Path
import argparse, hashlib, json, struct
from create_ums_fixtures89 import action,chunk,condition,mpq,scenario,trigger
from create_eud_unit95 import memory
LAYOUTS=[(0x64eed8,0x64eedc,112,8192),(0x63fe30,0x63fe34,36,65536),
         (0x57eb68,0x57eb70,64,65536),(0x64b2e0,0x64b2e4,20,65536)]
def create(legacy=False):
    data=scenario('settings');parts=[];at=0;strings=None
    while at+8<=len(data):
        n=struct.unpack_from('<I',data,at+4)[0];tag=data[at:at+4].decode();body=data[at+8:at+8+n];at+=8+n
        if tag in ('STR ','STRx'):strings=bytearray(body)
        elif tag!='TRIG':parts.append(chunk(tag,body))
    assert strings is not None
    strings.extend(bytes((-len(strings))%4));actions=[]
    for kind,(head,tail,stride,count) in enumerate(LAYOUTS):
        base=0x191943c8+len(strings);start=len(strings);strings.extend(bytes(stride*count))
        for i in range(count):
            struct.pack_into('<II',strings,start+i*stride,base+(i-1)*stride,base+(i+1)*stride)
            if kind==1 and not legacy:struct.pack_into('<I',strings,start+i*stride+16,10000+i)
        actions.extend([memory(head,base),memory(base,0),memory(tail,base+(count-1)*stride),memory(base+(count-1)*stride+4,0)])
    actions.extend([memory(0x64debc,40),action(45,group=0,unit=227,value=1,modifier=7)])
    parts.extend([chunk('STR ',bytes(strings)),chunk('TRIG',trigger([condition(22)],actions))])
    return b''.join(parts)
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args();a.output_dir.mkdir(parents=True,exist_ok=True)
    for name,legacy in [('eud95-pools',False),('eud95-pools-legacy',True)]:
        chk=create(legacy);archive=mpq(chk);(a.output_dir/(name+'.chk')).write_bytes(chk);(a.output_dir/(name+'.scx')).write_bytes(archive)
        print(json.dumps(dict(file=name+'.scx',sha256=hashlib.sha256(archive).hexdigest(),license='CC0-1.0')))
if __name__=='__main__':main()
