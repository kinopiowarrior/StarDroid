#!/usr/bin/env python3
"""Retain every original owners94 fixture and add an exact bounded EUP record."""
from pathlib import Path
import argparse, struct
from create_owners94 import create
from create_eud_unit95 import owners
from create_ums_fixtures89 import chunk, mpq

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('destination',type=Path);a=p.parse_args();create(a.destination)
    original=owners(True);result=[];at=0
    while at<len(original):
        tag=original[at:at+4].decode('ascii');n=struct.unpack_from('<I',original,at+4)[0];body=original[at+8:at+8+n];at+=8+n
        if tag=='UNIT':
            body=b''.join(body[i:i+36]for i in range(0,len(body),36)if body[i+16]==132)
            assert len(body)==36 and struct.unpack_from('<HH',body,12)==(28,3) and body[17]==0
        result.append(chunk(tag,body))
    chk=b''.join(result);(a.destination/'owners-bounded-eup.chk').write_bytes(chk);(a.destination/'owners-bounded-eup.scx').write_bytes(mpq(chk))

if __name__=='__main__':main()
