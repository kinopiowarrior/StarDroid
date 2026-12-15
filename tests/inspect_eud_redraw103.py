#!/usr/bin/env python3
"""Inspect the original Bounce Ball dirty-grid initializer in a VM failure dump."""
from pathlib import Path
import argparse,hashlib,json,struct

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--triggers',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True);a=p.parse_args()
    raw=a.triggers.read_bytes();start=0x109565D0;offset=start-0x10000000;rows=[]
    assert offset>=0 and offset+2408<=len(raw)
    for index in range(63):
        fields=struct.unpack_from('<6IH3BxH',raw,offset+328+32*index)
        address=(0x58A364+fields[4]*4+fields[6]*48)&0xffffffff
        assert fields[7]==45 and fields[8]==7 and fields[10]!=0x4353
        assert address==0x6CEFF8+index*4 and fields[5]==0x01010101
        rows.append(dict(action=index,address=f'0x{address:08X}',value='0x01010101',modifier='SetTo'))
    report=dict(analysisVerified=True,mapCompatibilityPassed=False,sourceSha256={str(Path(__file__)) :sha(Path(__file__))},
                inputSha256={str(a.triggers.resolve()):sha(a.triggers)},trigger=f'0x{start:08X}',
                requests=rows,meaning='Original Bounce Ball requests dirty-cell invalidation with nonzero bytes, rather than suppressing normal drawing.',
                limits=['Live memory dump identifies this original authored initializer; it is not a completed map playthrough.'])
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(dict(analysisVerified=True,verifiedDirtyDwords=len(rows))))
if __name__=='__main__':main()
