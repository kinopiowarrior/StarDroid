#!/usr/bin/env python3
"""Read the eight legacy freeze probes from a caller-owned 1.16.1 executable.

This tool only reads the input bytes; it never starts a Windows process.
The complete file checksum is pinned to an independently documented baseline.
"""
import argparse, hashlib, json, struct
from pathlib import Path
EXPECTED_SHA256='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
EXPECTED=[0x480d50,0,0x53454d54,0x47e6d0,0xc0,0x20,0,0x53534553]

def inspect(path):
    data=path.read_bytes();digest=hashlib.sha256(data).hexdigest()
    if digest!=EXPECTED_SHA256:raise ValueError('Executable is not the independently verified 1.16.1.1 reference')
    u16=lambda p:struct.unpack_from('<H',data,p)[0]
    u32=lambda p:struct.unpack_from('<I',data,p)[0]
    pe=u32(0x3c)
    if data[:2]!=b'MZ' or data[pe:pe+4]!=b'PE\0\0' or u16(pe+4)!=0x14c:raise ValueError('Expected PE32 x86 executable')
    opt=pe+24
    if u16(opt)!=0x10b:raise ValueError('Expected PE32 optional header')
    base=u32(opt+28);sections=[]
    for i in range(u16(pe+6)):
        at=opt+u16(pe+20)+i*40
        vs,rva,rs,ro=struct.unpack_from('<4I',data,at+8)
        sections.append((data[at:at+8].rstrip(b'\0').decode('ascii'),rva,rs,ro))
    probes=[]
    for player,expected in enumerate(EXPECTED):
        sentinel=0x51a284+12*player;address=sentinel+2376;rva=address-base
        matches=[(name,ro+rva-start) for name,start,rs,ro in sections if start<=rva and rva+4<=start+rs]
        if len(matches)!=1:raise ValueError('Probe is not uniquely file-backed')
        section,offset=matches[0];actual=u32(offset)
        if actual!=expected:raise ValueError('Probe differs from independent expected word')
        probes.append(dict(player=player+1,sentinel=hex(sentinel),address=hex(address),section=section,fileOffset=offset,value=hex(actual)))
    return dict(passed=True,executableSha256=digest,executableExecuted=False,probeCount=len(probes),probes=probes,
        independentReference='https://github.com/NiteKat/bw116inputfix/blob/6044b5e605026459ba28b4323cf95a8f4c166f52/README.md')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('--output',type=Path)
    a=p.parse_args();text=json.dumps(inspect(a.executable),indent=2)+'\n'
    if a.output:a.output.write_text(text)
    print(text,end='')
