#!/usr/bin/env python3
"""Pinned original 1.16.1 AI witnesses, inspected without running the executable."""
from pathlib import Path
import argparse,hashlib,json
ROOT=Path(__file__).resolve().parents[1]
ROWS=[
 (0x45bb18,'6bff3c','time_jump multiplies its unsigned byte operand by 60 seconds'),
 (0x45bb20,'393df8d65800','time_jump compares against scenario elapsed seconds, not AI frames'),
 (0x45bb26,'0f8234fdffff','time_jump branches only when the elapsed-minute threshold is reached'),
 (0x45bb52,'8b148d24235800','notowns_jump reads actual player unit-count table'),
 (0x45bb87,'8b148d24235800','if_owned reads the same actual player unit-count table'),
 (0x45c2d8,'83c902','killable marks the current thread killability flag'),
 (0x45c2e3,'8b0d00c16800','kill_thread iterates the global AI thread list, with no owner filter'),
 (0x45c2f4,'a802','kill_thread tests killability'),
 (0x45c2f8,'83c804','kill_thread marks pending removal; interpreter continues'),
 (0x45cbf5,'f6403004','scheduler tests pending kill only after its sleep countdown'),
 (0x45ba3c,'c7460c1e000000','wait_upgrades retries after 30 frames'),
 (0x43651c,'3c01','AI request completion distinguishes upgrade requests from technology'),
 (0x4365a6,'3c02','Technology requests also participate in campaign research-start waiting'),
 (0x4365ad,'a820','Pending research only clears the ready flag in campaign policy'),
 (0x4365c7,'25fffb0000','Unstarted research clears the wait_upgrades ready flag'),
 (0x45c15f,'8b4e10','set_gencmd is per player'),
 (0x43c3a6,'0fb64e4c3b4d08','make_patrol filters units by the script owner'),
 (0x43c3af,'f786dc00000000000200','make_patrol requires the movable status bit'),
 (0x43c413,'b398','Retail make_patrol issues AIPatrol 152, not normal Patrol 146'),
]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();raw=a.exe.read_bytes();h=hashlib.sha256(raw).hexdigest()
 if h!='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46':raise ValueError('Unexpected original reference executable')
 rows=[]
 for at,expected,meaning in ROWS:
  actual=raw[at-0x400000:at-0x400000+len(bytes.fromhex(expected))].hex();rows.append(dict(address=hex(at),expected=expected,actual=actual,meaning=meaning,passed=actual==expected))
 sourceSha256={name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest() for name in ('tests/inspect_ums_ai111.py','patches/native-ums-ai111.patch')}
 result=dict(build=111,sourceSha256=sourceSha256,referenceSha256=h,staticOnly=True,passed=all(row['passed']for row in rows),witnesses=rows)
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2));raise SystemExit(not result['passed'])
if __name__=='__main__':main()
