#!/usr/bin/env python3
"""Original 1.16.1 AI request witnesses; static inspection only, never execution."""
from pathlib import Path
import argparse,hashlib,json
ROOT=Path(__file__).resolve().parents[1]
ROWS=[
 (0x4323d3,'83f81e','build/player_need quantities above30 are rejected'),
 (0x431fb5,'83f864','town request slot capacity is100'),
 (0x45be1f,'6a50','player_need priority is80'),
 (0x45be21,'ba01000000','player_need uses the global-count request flag'),
 (0x4363d0,'f6c101','player_need request flag selects actual player counter'),
 (0x4363e3,'8b048d24235800','global request reads actual unit count'),
 (0x45b980,'80fb4c','train and do_morph select distinct completed/object counters'),
 (0x45b9ab,'66899708016900','train and do_morph set the player-global wanted unit'),
 (0x45b9b2,'0f84a8feffff','do_morph continues immediately rather than sleeping'),
 (0x45b90e,'c7460c1e000000','train retries after30 frames'),
 (0x4338ed,'66c780080169000000','wanted unit is consumed and cleared'),
 (0x43393d,'813cbdf0f0570058020000','default production requires600 minerals'),
 (0x43394a,'813cbd20f157002c010000','default production requires300 gas'),
 (0x45c0ff,'808e0001690004','defaultbuild_off disables fallback production'),
 (0x45c11a,'80a600016900fb','default_build reenables fallback production'),
 (0x447842,'7504','define_max zero means unlimited'),
 (0x447848,'80fbff','define_max255 prohibits production'),
 (0x45bd2d,'808e0001690010','farms_notiming sets the supply no-timing bit'),
 (0x45bd48,'80a600016900ef','farms_timing clears the supply no-timing bit'),
 (0x4337b4,'83ff0d','automatic supply uses13 half-supply margin'),
 (0x4388e2,'83f803','build_bunkers selects at most3 regions'),
 (0x438844,'83f806','build_turrets selects at most6 regions'),
 (0x436bf0,'f60102','wait_bunkers observes pending region bit2'),
 (0x436bb0,'f60110','wait_turrets observes pending region bit16'),
 (0x45c97b,'e8504cfcff','fatal_error calls original fatal runtime'),
 (0x4479ce,'3c3f','retail current spending capacity is63 entries'),
 (0x447a14,'3a54c118','retail spending heap compares request priority bytes'),
 (0x43605a,'f6800001690020','unaffordable unit spending distinguishes campaign policy'),
 (0x436171,'751f','campaign unaffordable spending remains pending'),
 ]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 raw=a.exe.read_bytes();sha=hashlib.sha256(raw).hexdigest()
 if sha!='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46':raise ValueError('Unexpected original reference executable')
 rows=[]
 for at,expected,meaning in ROWS:
  actual=raw[at-0x400000:at-0x400000+len(bytes.fromhex(expected))].hex()
  rows.append(dict(address=hex(at),expected=expected,actual=actual,meaning=meaning,passed=actual==expected))
 result=dict(build=112,passed=all(r['passed']for r in rows),staticOnly=True,referenceSha256=sha,witnesses=rows,
  sourceSha256={f:hashlib.sha256((ROOT/f).read_bytes()).hexdigest()for f in ('tests/inspect_ums_requests112.py','patches/native-ums-requests112.patch')})
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2));raise SystemExit(not result['passed'])
if __name__=='__main__':main()
