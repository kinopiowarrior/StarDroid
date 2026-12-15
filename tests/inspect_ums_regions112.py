#!/usr/bin/env python3
"""Pinned original 1.16.1 AI witnesses, inspected without running the executable."""
from pathlib import Path
import argparse,hashlib,json
ROOT=Path(__file__).resolve().parents[1]
ROWS=[(4571935, '508b4628518b4e24e884edfdff85c00f852cf5ffff8b45080fb7d7895008', 'rush passes category/location/player and branches on zero return'), (4436418, '33c0', 'rush target probe clears pending attack force before category comparison'), (4484006, '8a88fb00690080a001016900f784c97408fec98888fb006900', 'successful expansion attack clears target flag and decrements nonzero attack budget'), (4572029, '808e0101690008', 'target_expansion sets the player flag, not town center'), (4857240, 'c646540f', 'AIPatrol advances its region state machine at15-frame timer intervals'), (4441107, 'b398', 'make_patrol issues AIPatrol152'), (4570259, '8b46108a0d2826690069c0e804000080880001690002888817016900', 'start_town/start_areatown copy the global original difficulty'), (4573179, '80ba1701690000', 'easy_attack is enabled only for original difficulty0'), (4572277, '2bc20fb655ff3bc27f028bc2', 'prep_down subtracts saved amount then applies the minimum'), (4488298, '33d28d441efff7f34883f8037605b803000000', 'harass_factor derives bounded wave multiplication from enemy strength'), (4570115, '5750e85666fdff3bc70f834efcffff', 'region_size calls connected tile sum and branches below threshold'), (4689376, '558bec83ec14568bf00fb646', 'AtkMoveEP is a distinct original region-aware order handler'), (4689600, '558bec83ec14538bd80fb643', 'HarassMove is a distinct original military-region order handler'), (4684000, '568bf08a465484c00f858b00', 'GuardPost is a distinct original guard-home order handler'), (4686992, '566a008bf06a016a008bcee8', 'ComputerReturn is a distinct original guard return/combat handler')]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();raw=a.exe.read_bytes();h=hashlib.sha256(raw).hexdigest()
 if h!='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46':raise ValueError('Unexpected original reference executable')
 rows=[]
 for at,expected,meaning in ROWS:
  actual=raw[at-0x400000:at-0x400000+len(bytes.fromhex(expected))].hex();rows.append(dict(address=hex(at),expected=expected,actual=actual,meaning=meaning,passed=actual==expected))
 sourceSha256={name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest() for name in ('tests/inspect_ums_regions112.py','patches/native-ums-regions112.patch')}
 result=dict(build=112,sourceSha256=sourceSha256,referenceSha256=h,staticOnly=True,passed=all(row['passed']for row in rows),witnesses=rows)
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2));raise SystemExit(not result['passed'])
if __name__=='__main__':main()
