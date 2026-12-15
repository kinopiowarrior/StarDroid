#!/usr/bin/env python3
"""Verify numeric 1.16.1 CHK-loader facts; never execute the supplied PE."""
from pathlib import Path
import argparse, hashlib, json, struct

def inspect(path):
    data=path.read_bytes()
    digest=hashlib.sha256(data).hexdigest()
    if digest!='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46':
        raise ValueError('Expected the verified caller-owned 1.16.1 executable')
    pe=struct.unpack_from('<I',data,0x3c)[0]; optional=pe+24
    base=struct.unpack_from('<I',data,optional+28)[0]
    start=optional+struct.unpack_from('<H',data,pe+20)[0]; sections=[]
    for i in range(struct.unpack_from('<H',data,pe+6)[0]):
        offset=start+40*i; vs,rva,rs,ro=struct.unpack_from('<4I',data,offset+8)
        sections.append((rva,vs,rs,ro))
    def get(va,n):
        for rva,vs,rs,ro in sections:
            d=va-base-rva
            if 0<=d and d+n<=rs:return data[ro+d:ro+d+n]
        raise ValueError('No PE file backing for '+hex(va))
    expected={
        0x4cb2a3:'817d0cec1300007406', # 255 records: require 5,100 bytes.
        0x4cb2cb:'bf60dc5800f3a5',     # Copy into live location table.
        0x4cb2f3:'817d0c000500007406', # 64 records: require 1,280 bytes.
        0x4cb31b:'bf60dc5800f3a5',
        0x4cf733:'663d0200731d',       # Old save conversion only, version<2.
        0x4cf73f:'b940010000be40d75800bf60dc5800891540dc5800f3a5',
    }
    for va,hexbytes in expected.items():
        wanted=bytes.fromhex(hexbytes)
        if get(va,len(wanted))!=wanted:raise ValueError('Instruction mismatch at '+hex(va))
    dispatch={}
    for callback,records in ((0x4cb2a0,255),(0x4cb2f0,64)):
        needle=b'MRGN'+struct.pack('<I',callback)+struct.pack('<I',1)
        offsets=[]; at=0
        while (at:=data.find(needle,at))>=0:offsets.append(at);at+=1
        if not offsets:raise ValueError('Missing CHK MRGN dispatch record')
        dispatch[str(records)]=dict(callback=hex(callback),fileOffsets=offsets,liveAddress='0x58dc60')
    zero=False
    for rva,vs,rs,ro in sections:
        offset=0x58d740-base-rva
        if rs<=offset and offset+1280<=vs:zero=True
    if not zero:raise ValueError('Legacy arena lacks zero-filled PE loader backing')
    return dict(build=97,passed=True,executableSha256=digest,dispatch=dispatch,
                instructionFactsVerified=len(expected),freshProcessZeroBacking=True,
                oldSaveConversionSource='0x58d740',oldSaveConversionBytes=1280,
                executableRun=False,limits=['Static executable analysis, not a Windows runtime test.',
                'Fresh games use independent zeroed scratch; no previous-process residue is reproduced.'])

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('executable',type=Path);p.add_argument('--report',type=Path,required=True)
    a=p.parse_args();report=inspect(a.executable)
    a.report.parent.mkdir(parents=True,exist_ok=True)
    a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report))
