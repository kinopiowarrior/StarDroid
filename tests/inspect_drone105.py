#!/usr/bin/env python3
"""Validate narrow static witnesses for DroneBuild target-before-queue ordering; never execute PE."""
from pathlib import Path
import argparse,hashlib,json
ROWS=[(5164166, '02', 'Order26 selects dispatch entry2'), (5164004, 'e4c54e00', 'Dispatch entry2 points to4EC5E4'), (5162468, '56e8a61af7ff', 'Order26 calls DroneBuild45E090'), (4579483, '8b460c668b4814663b4e58570f85e6010000', 'X mismatch branches before queue access'), (4579501, '668b5016663b565a0f85d8010000', 'Y mismatch branches before queue access'), (4579515, '0fb686a4000000668b9c4698000000', 'Queue index and slot are read only after both comparisons'), (4579987, '8b402080780a0a7510', 'Mismatch adjusts shadow modifier10'), (4579999, 'b1073ad1740780480c0188480f', 'Shadow offset7 also marks redraw'), (4580015, 'e8eca00300', 'Mismatch refreshes sprite'), (4580020, '8b7e7433c03bf8b396bae4000000', 'Mismatch uses existing order queue and ResetCollision150'), (4580049, 'e86a620100', 'Prepend ResetCollision before an existing order'), (4580077, 'e8fe620100', 'Create ResetCollision when order queue is empty'), (4674604, '81e1ffefffff', 'Order completion clears uninterruptible bit')]

def main():
 p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();raw=a.exe.read_bytes();h=hashlib.sha256(raw).hexdigest();assert h=='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
 rows=[]
 for at,expect,note in ROWS:
  value=raw[at-0x400000:at-0x400000+len(bytes.fromhex(expect))].hex();rows.append(dict(address=hex(at),expected=expect,actual=value,meaning=note,passed=value==expect))
 result=dict(build=105,referenceSha256=h,staticOnly=True,passed=all(x['passed']for x in rows),witnesses=rows);a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result));raise SystemExit(not result['passed'])
if __name__=='__main__':main()
