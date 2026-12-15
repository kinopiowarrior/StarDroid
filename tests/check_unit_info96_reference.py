#!/usr/bin/env python3
"""Independently verify every virtual unit-information word against retail bytes."""
import argparse, hashlib, json, re, struct
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
EXPECTED='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'

def inspect(path):
    data=path.read_bytes();digest=hashlib.sha256(data).hexdigest()
    if digest!=EXPECTED:raise ValueError('Expected independently verified retail 1.16.1.1 executable')
    u16=lambda offset:struct.unpack_from('<H',data,offset)[0]
    u32=lambda offset:struct.unpack_from('<I',data,offset)[0]
    pe=u32(0x3c);opt=pe+24
    if data[:2]!=b'MZ' or data[pe:pe+4]!=b'PE\0\0' or u16(pe+4)!=0x14c or u16(opt)!=0x10b:raise ValueError('Expected x86 PE32 file')
    base=u32(opt+28);sections=[]
    for index in range(u16(pe+6)):
        at=opt+u16(pe+20)+40*index
        _,start,size,offset=struct.unpack_from('<4I',data,at+8)
        sections.append((start,size,offset))
    rva=0x5193a0-base;size=228*12
    matches=[offset+rva-start for start,length,offset in sections if start<=rva and rva+size<=start+length]
    if len(matches)!=1:raise ValueError('Unit-information table is not uniquely file-backed')
    expected=list(struct.iter_unpack('<3I',data[matches[0]:matches[0]+size]))
    header=ROOT/'native-engine/eud_unit_info96.h'
    pattern=r'\{\{(0x[0-9a-f]{8})u, (0x[0-9a-f]{8})u, (0x[0-9a-f]{8})u\}\}'
    actual=[tuple(int(word,16) for word in row) for row in re.findall(pattern,header.read_text())]
    if actual!=expected:raise ValueError('Compiled unit-information defaults differ from retail table')
    return dict(passed=True,executableExecuted=False,executableSha256=digest,headerSha256=hashlib.sha256(header.read_bytes()).hexdigest(),entries=228,verifiedWords=684,address='0x005193A0')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('executable',type=Path);parser.add_argument('--output',type=Path)
    args=parser.parse_args();result=json.dumps(inspect(args.executable),indent=2)+'\n'
    if args.output:args.output.write_text(result)
    print(result,end='')
