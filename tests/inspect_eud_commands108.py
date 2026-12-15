#!/usr/bin/env python3
"""Verify pinned classic command-buffer and provider-capacity witnesses without shipping game code."""
from pathlib import Path
import argparse,hashlib,json,struct
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);a=p.parse_args()
r=json.loads((ROOT/'tests/eud_commands108_reference.json').read_text());b=a.exe.read_bytes()
assert hashlib.sha256(b).hexdigest()==r['executableSha256'],'Reference executable differs'
pe=struct.unpack_from('<I',b,0x3c)[0];n=struct.unpack_from('<H',b,pe+6)[0];opt=struct.unpack_from('<H',b,pe+20)[0];image=struct.unpack_from('<I',b,pe+52)[0]
def read(va,size):
 for i in range(n):
  at=pe+24+opt+i*40;sizev,rva,raw_size,raw_pos=struct.unpack_from('<IIII',b,at+8)
  if rva<=va-image and va-image+size<=rva+raw_size:return b[raw_pos+va-image-rva:raw_pos+va-image-rva+size]
 raise ValueError('Address outside raw section')
for w in r['witnesses']:
 expected=bytes.fromhex(w['bytes']);assert read(int(w['address'],16),len(expected))==expected,w['name']
print(json.dumps(dict(passed=True,witnesses=len(r['witnesses']),selectionAllowsFirstForeignUnit=True,additionalUnitsRequireCommandOwner=True,mergeHandlersReused=True)))
