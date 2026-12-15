#!/usr/bin/env python3
"""Validate narrow static witnesses for CloakNearbyUnits None-weapon alias and coordinate semantics; never execute PE."""
from pathlib import Path
import argparse,hashlib,json
ROWS=[(4791334, '0fb74764538a98e0166600', 'Cloak source type selects its own air-weapon byte'), (4791355, 'e8303cfeff', 'Cloak calls max-range consumer without None guard'), (4675906, '0fb6c38b04857074650003c1', 'Range consumer indexes full byte weapon ID without None guard'), (4791373, '8bd88bc28d341a8bd12bc32bd303cb6685', 'Full DWORD range used for rectangle arithmetic'), (4791391, '668945f8668975fc668955fa66894dfe', 'Search rectangle stores four signed16 coordinates'), (4791417, '0fb705508462000fbff63bf07e0a66a1508462006689', 'Right map bound clamp uses signed16 coordinate'), (4791454, '66a1b48462000fb7d00fbfc93bca7e04668945fe', 'Bottom map bound clamp uses signed16 coordinate'), (4791508, '663d4700746b663d56007465', 'Arbiter and Danimoth targets excluded'), (4791530, 'f6c1017556f786dc00000000000040754af6c5087545', 'Building hallucination and accessory targets excluded'), (4791552, '663d0e00743f807e4dae74398a464c3a474c7531', 'Nuke WarpIn and other-owner targets excluded'), (4791572, '56538bcfe8f3f1f9ff85c074248bc6e868faffff', 'Unsigned-range distance check followed by actual cloak counter/list consumer'), (4791592, '8b86dc000000f6c40875120d000800008986dc000000', 'Passive cloak status is applied'), (4395042, '3945081bc05f40', 'Range distance comparison uses unsigned borrow'), (4390985, '3bf87e633bd17d5f8b75f43934d57cff66007d53', 'Empty/inverted endpoint search returns no candidates')]

def main():
 p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();raw=a.exe.read_bytes();h=hashlib.sha256(raw).hexdigest();assert h=='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
 rows=[]
 for at,expect,note in ROWS:
  value=raw[at-0x400000:at-0x400000+len(bytes.fromhex(expect))].hex();rows.append(dict(address=hex(at),expected=expect,actual=value,meaning=note,passed=value==expect))
 result=dict(build=105,referenceSha256=h,staticOnly=True,passed=all(x['passed']for x in rows),witnesses=rows);a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result));raise SystemExit(not result['passed'])
if __name__=='__main__':main()
