#!/usr/bin/env python3
"""Original CC0 fixture with genuine authored out-of-palette COLR bytes."""
from pathlib import Path
import argparse, struct
from create_eud_save95 import make
from create_ums_fixtures89 import chunk, mpq

def colors():
    source=make();output=[];at=0;found=False
    while at+8<=len(source):
        tag=source[at:at+4].decode('ascii');n=struct.unpack_from('<I',source,at+4)[0]
        data=source[at+8:at+8+n]
        if tag=='COLR':
            data=bytes([22,1,2,3,4,22,22,22]);found=True
        output.append(chunk(tag,data));at+=8+n
    assert found and at==len(source)
    return b''.join(output)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('output',type=Path);a=p.parse_args()
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_bytes(mpq(colors()));print(a.output)
