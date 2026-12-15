#!/usr/bin/env python3
"""Pinned stock1161 transformation and own-player casualty witnesses; static only."""
from pathlib import Path
import argparse,hashlib,json
ROWS=[
 (0x491f67,'e8e491feff84c07506','Consume target check rejects every nonzero unit-race result'),
 (0x47b150,'0fb748648a81a0376600a801740332c0c3','Original race helper returns zero only for Zerg groupflag'),
 (0x4ea549,'0fb6564c895dfce89be5f9ff','Infested CC reads Queen player then calls death/kill accounting before changing its unit ID'),
 (0x4ea575,'66895f64','New infestation unit ID is assigned after accounting'),
 (0x488b65,'ff048d64a358003bd07479','Death counter is incremented, then same-owner source skips kill credit'),
 (0x488b70,'83fa087374','Kill credit requires source player0..7'),
 (0x488b9b,'ff0495f41f58000fb747640fb70c45b83e6600010c9554205800','Building kill count and destroy-score credit use the old type'),
 (0x4f47de,'0fb6d3e80a43f9ff8bc7e8230ff8ff','Consume records victim casualty then removes the unit'),
 (0x4f47ed,'f787dc00000000000040','Consume hallucination gate applies after removal before energy gain'),
]
def main():
 p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();b=a.exe.read_bytes();h=hashlib.sha256(b).hexdigest()
 if h!='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46':raise ValueError('Unexpected original1161 reference')
 rows=[]
 for at,want,why in ROWS:
  got=b[at-0x400000:at-0x400000+len(bytes.fromhex(want))].hex();rows.append(dict(address=hex(at),expected=want,actual=got,meaning=why,passed=want==got))
 root=Path(__file__).resolve().parents[1]
 sources=('tests/inspect_ums_accounting112.py','patches/native-ums-accounting112.patch',
          'native-engine/bwgame.h','native-engine/web/sandbox.h','native-engine/web/campaign.h')
 receipts={name:hashlib.sha256((root/name).read_bytes()).hexdigest()for name in sources}
 r=dict(build=112,staticOnly=True,staticEvidenceOnly=True,referenceSha256=h,
        inputSha256={str(a.exe.resolve()):h},sourceSha256=receipts,
        passed=all(x['passed']for x in rows),witnesses=rows)
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(r,indent=2)+'\n');print('RESULT '+json.dumps(dict(passed=r['passed'],witnesses=len(rows))));raise SystemExit(not r['passed'])
if __name__=='__main__':main()
