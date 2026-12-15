#!/usr/bin/env python3
"""Validate narrow static witnesses for classic flag lifecycle; never execute PE."""
from pathlib import Path
import argparse,hashlib,json
ROWS=[
(0x49f130,'f604858040660008','Owner transfer performs CTF drop logic only for worker DAT types'),
(0x49f13b,'8b87c00000003bc3741b66817864d700','Owner transfer reads worker carried powerup atCUnit+C0 and checks Flag215'),
(0x49f14d,'8a4d083a484c740580f908720657e8104a0500','Worker drops if new owner equals flag owner or is nonplayable'),
(0x423e90,'a14872590056668b7064689b000000','PlaceCOP reads selected unit type and submits order155'),
(0x4e401b,'e890fff8ff','COP uses existing building placement validation'),
(0x4e4061,'668b4e5a668b46588bd6e880790000','COP updates actual unit position'),
(0x4e40aa,'66c78694000000e400','Successful placement sets per-unit buttonset228'),
(0x4e4111,'bae4000000b399e8d304f9ff','Placement ends in Init153'),
(0x4e4213,'813df8d65800580200007277','Init waits global frame600'),
(0x4e4224,'66c78694000000e400','Init clears per-unit placement buttons'),
(0x4e426b,'b9d7000000e85bc7fbff','Init creates Flag215'),
(0x4e428e,'b19ae87b10f9ff','Init enters Started154'),
(0x4e4133,'8a464c3a424c','Capture compares unit owner with beacon owner'),
(0x4e4153,'66817864d700','Matching-owner worker must carry Flag215'),
(0x4e4165,'e8f6fa0000','Capture consumes worker-carried powerup'),
(0x4e416e,'66817e64d700','Other-owner visible Flag is consumed on the beacon'),
(0x4e41e2,'bb30414e00','Started scans its real unit collision rectangle'),
(0x4e41f8,'c686850000000f','Started resets main order timer15'),
(0x440934,'f604858040660008','Pickup requires worker DAT bit'),
(0x440944,'a801742ba8107527','Pickup requires complete,notburrowed'),
(0x44094c,'a9000000407520','Hallucinated workers cannot pick flags'),
(0x440953,'8b81c000000085c07516','Worker already carrying powerup excluded'),
(0x440965,'8a524c3a514c7406','Flag owner cannot pick up own flag'),
(0x4f3e34,'8d50e883c018','Pickup rectangle extends24px around flag'),
(0x4f3d8e,'899fd4000000','Powerup stores carrier atCUnit+D4'),
(0x4f3daa,'0fb64f4c894830','Carried flag overlay gets flagowner color'),
(0x4f3cc9,'c683e000000000','Mineral/gas carry state clears before powerup pickup'),
(0x4f3c26,'66817e64d700','Flag drop uses distinct order17 when terrainvalid'),
(0x4f3c40,'898ed4000000','Drop clears powerup carrier pointer'),
(0x4f3eb5,'66c786ac0000005101','Dropped flag initializes337-order-tick return countdown'),
(0x4f3ed5,'48668986ac000000','Dropped flag countdown decrements once perorder'),
(0x4f3ee2,'8b86d0000000','Return reads original flagposition'),
(0x4f3f0c,'b161e8fd13f8ff','Return changes to PowerupIdle97'),
]
def main():
 p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();raw=a.exe.read_bytes();h=hashlib.sha256(raw).hexdigest();assert h=='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
 rows=[]
 for at,expect,note in ROWS:
  value=raw[at-0x400000:at-0x400000+len(bytes.fromhex(expect))].hex();rows.append(dict(address=hex(at),expected=expect,actual=value,meaning=note,passed=value==expect))
 result=dict(build=105,referenceSha256=h,staticOnly=True,passed=all(x['passed']for x in rows),witnesses=rows);a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result));raise SystemExit(not result['passed'])
if __name__=='__main__':main()
