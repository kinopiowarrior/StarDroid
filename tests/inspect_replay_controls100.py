#!/usr/bin/env python3
"""Static-only witnesses for original replay callback return/packet semantics."""
from pathlib import Path
import argparse,hashlib,json

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--build',type=int,default=100);a=p.parse_args()
    raw=a.reference.read_bytes();digest=hashlib.sha256(raw).hexdigest()
    assert digest=='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
    witnesses=[
        (0x4bfa60,'8b0d140f6d0085c9740e','Replay command consumer ignores packet86 in live games'),
        (0x4bfa6a,'8a50018b48068b4002','Replay command consumer decodes pause byte, multiplier and speed DWORDs'),
        (0x4deac0,'a1140f6d0085c07415','Play/pause checks replay mode'),
        (0x4deace,'3b058c2651007508','Play/pause checks controlling player'),
        (0x4deade,'33c0c20400','Outside playback/controller returns disabled zero'),
        (0x4deb06,'833dd4df6c00067509833d58e0500010','Speed-up upper bound: speed6 multiplier16'),
        (0x4deb18,'a1b0116d0085c07406','Paused speed-up is hidden'),
        (0x4deb21,'83c8ffc20400','Hidden requirement returns negative one'),
        (0x4deb56,'8b0dd4df6c0085c9b8010000007508390558e05000','Slow-down lower bound speed0 multiplier>=1'),
        (0x4deb6d,'8b0db0116d0085c97408','Paused slow-down is hidden'),
        (0x4df266,'a1b0116d0085c07542','Speed-up while paused emits no packet'),
        (0x4df27e,'83f8017e09d1f8','Speed0 speed-up halves multiplier above1'),
        (0x4df287,'83f906730341eb0783f8107d0203c0','Speed-up raises index below6, else doubles multiplier below16'),
        (0x4df296,'894df6ba0a0000008d4df4c645f456c645f5008945fa','Speed-up packet86, pause0, two DWORD operands, ten bytes'),
        (0x4df2d7,'85c00f94c0894df68955fa','Play/pause inverts pause and preserves index/multiplier'),
        (0x4df2e2,'ba0a0000008d4df4c645f4568845f5','Play/pause packet86 ten-byte layout'),
        (0x4df306,'a1b0116d0085c07542','Slow-down while paused emits no packet'),
        (0x4df31f,'83f8017e08d1f8','Speed6 slow-down halves multiplier above1'),
        (0x4df328,'85c9760349eb0783f8017d0203c0','Slow-down lowers positive index; at0 normal multiplier stays unchanged'),
        (0x4df336,'894df6ba0a0000008d4df4c645f456c645f5008945fa','Slow-down packet86 ten-byte layout'),
        (0x4deb98,'a3d4df6c00890d58e050008915b0116d00','Replay-control consumer stores speed, multiplier and pause'),
        (0x4debad,'6bc038','Speed0 interval scales by multiplier'),
        (0x4debf8,'33d2b8a7000000f7f1','Other speed intervals divide by multiplier'),
    ]
    rows=[]
    for address,expected,meaning in witnesses:
        actual=raw[address-0x400000:address-0x400000+len(expected)//2].hex()
        rows.append(dict(address=hex(address),expected=expected,actual=actual,passed=actual==expected,meaning=meaning))
    report=dict(build=a.build,passed=all(x['passed']for x in rows),staticOnly=True,referenceSha256=digest,witnesses=rows)
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(dict(passed=report['passed'],witnesses=len(rows))));return not report['passed']
if __name__=='__main__':raise SystemExit(main())
