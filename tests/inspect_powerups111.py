#!/usr/bin/env python3
"""Pinned retail witnesses for common cargo and the corrected CTF clock."""
from pathlib import Path
import argparse, hashlib, json
from inspect_ctf105 import ROWS as HISTORICAL

ROWS = [(at, expect, ('CTF Init waits for 600 elapsed game seconds at 58D6F8, not frame600'
        if at == 0x4e4213 else note)) for at, expect, note in HISTORICAL]
ROWS += [
    (0x489d34,'66a1c0096500668bd066486685d266a3c0096500754d','Elapsed seconds advance only when the 16-frame divider expires'),
    (0x489d4a,'8b0df8d65800a1f4d65800413bc3890df8d65800','58D6F8 is incremented as elapsed seconds'),
    (0x489d7e,'66c705c00965000f00','Elapsed clock divider resets to15 for the next sixteen frames'),
    (0x48dc0a,'813df8d658005802000077ee','CTF build packet rejects elapsed seconds above600'),
    (0x44095d,'66817a64d7007508','Only Flag215 adds an ownership restriction; other powerups allow their own player'),
    (0x44096d,'b801000000c333c0c3','Complete pickup filter returns without checking disability, playable owner or mineral/gas carry'),
    (0x4f3e4a,'bb300944008d45f8668955fa66894dfee82144ffff','Powerup order uses first-match unit iterator with common eligibility callback'),
    (0x4f3bda,'0fbf86d00000000fbfbed200000033db','Invalid drop terrain falls back to the object original position'),
    (0x4f3c26,'66817e64d700750685dbb1117502b161','Only a dropped Flag uses return-timer order17; other powerups remain idle97'),
    (0x4f3e10,'558bec83ec08578bf88b470cf6400e207405e86926ffff8b470c33c9668b48160fbf40148d50e883c01853668955f88d51e8668945fc83c11857bb300944008d45f8668955fa66894dfee82144ffff85c05b742f5750e835feffffb801000000a3b0c16800a274ac6800a2f8c16800c705e8c1680000000000c705ecc16800000000005f8be55dc3','Complete PowerupIdle body performs pickup without testing or writing main-order timer54'),
    (0x4f3c36,'e8d516f8ff8b450833c9898ed40000005e8888e00000008988c00000005b5f8be55dc20400','Drop selects idle order and clears links without assigning an additional pickup delay'),
]

def main():
    p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
    raw=a.exe.read_bytes();digest=hashlib.sha256(raw).hexdigest()
    assert digest=='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
    rows=[]
    for at,expect,meaning in ROWS:
        actual=raw[at-0x400000:at-0x400000+len(bytes.fromhex(expect))].hex()
        rows.append(dict(address=hex(at),expected=expect,actual=actual,meaning=meaning,passed=actual==expect))
    root=Path(__file__).resolve().parents[1]
    sources={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in (Path(__file__).resolve(),root/'tests/inspect_ctf105.py')}
    result=dict(build=111,sourceSha256=sources,inputSha256={str(a.exe.resolve()):digest},referenceSha256=digest,staticOnly=True,staticEvidenceOnly=True,passed=all(x['passed'] for x in rows),witnesses=rows,
                correctedHistoricalInterpretation='test105 treated58D6F8 as frames; it is elapsed game seconds. Historical evidence files are retained unchanged.',
                primaryReferences=['https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/orders/powerup.cpp',
                                   'https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/recv_commands/CMDRECV_Build.cpp'])
    a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(dict(passed=result['passed'],witnesses=len(rows),failures=[x for x in rows if not x['passed']])));raise SystemExit(not result['passed'])
if __name__=='__main__':main()
