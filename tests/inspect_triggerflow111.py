#!/usr/bin/env python3
"""Pinned original1161 trigger-result witnesses. Static inspection only."""
from pathlib import Path
import argparse,hashlib,json
ROWS=[
 (0x48913b,'a802','Trigger flags2 checked each time its actions execute'),
 (0x489145,'a1b0096500c6807409650004','Flag2 writes live CurrentPlayer pendingresult4'),
 (0x48a4d0,'83f808a3b0096500','Outer loop sets CurrentPlayer for each owner list'),
 (0x48946e,'8935ac09650075128bc6e883fdffff85c0740cc6866709000000e8a3fcffff','Node loop invokes conditions/actions without resetting CurrentPlayer'),
 (0x48948d,'8b760485f67fce5ec3','Next-node loop preserves CurrentPlayer'),
 (0x48a4a3,'891574096500','Per-pass pending result array begins cleared'),
 (0x4c52cb,'80f903740580f904750333c0c3','Defeat yields on pendingresult3or4'),
 (0x4c507c,'3c0374043c04750333c0c3','Draw yields on pendingresult3or4'),
 (0x4c5328,'c6817409650003','Victory writes pending3 without an earlier-result guard'),
 (0x48a260,'80b87409650003','Any pendingresult at least3 initiates winner settlement'),
 (0x48a290,'8a887409650084c975123bc6c6807409650002','Unsettled opponents receive pendingdefeat2'),
 (0x4897c3,'c680a409650001','Original participating-player mask initialized separately'),
 (0x48a2c7,'803d7409650003','Draw comparison counts initialparticipants with pendingresult>=3'),
 (0x48a390,'8a837409650084c074228a8b00d7580084c97518','Commit only a nonzero pending result to an unset result'),
 (0x48a3e6,'84c074093c047405','Result4 retains the running trigger list'),
 (0x48a43c,'83e802','Result dispatch handles defeat2'),
 (0x48a44a,'48740583e802750a','Result dispatch handles victory3/draw5;4doesnotendgame'),
]
def main():
 p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();raw=a.exe.read_bytes();h=hashlib.sha256(raw).hexdigest()
 if h!='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46':raise ValueError('Unexpected original reference executable')
 rows=[]
 for at,expect,meaning in ROWS:
  value=raw[at-0x400000:at-0x400000+len(bytes.fromhex(expect))].hex();rows.append(dict(address=hex(at),expected=expect,actual=value,meaning=meaning,passed=value==expect))
 result=dict(build=111,referenceSha256=h,staticOnly=True,passed=all(x['passed']for x in rows),witnesses=rows)
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n');print('RESULT '+json.dumps(result));raise SystemExit(not result['passed'])
if __name__=='__main__':main()
