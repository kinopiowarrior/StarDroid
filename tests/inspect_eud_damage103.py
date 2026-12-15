#!/usr/bin/env python3
"""Verify the exact damage table and x86 consumer in caller-owned retail data."""
from pathlib import Path
import argparse,hashlib,json,struct
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);a=p.parse_args()
reference=json.loads((ROOT/'tests/eud_damage103_reference.json').read_text());b=a.exe.read_bytes()
assert hashlib.sha256(b).hexdigest()==reference['executableSha256'],'Reference executable differs'
pe=struct.unpack_from('<I',b,0x3c)[0];n=struct.unpack_from('<H',b,pe+6)[0];opt=struct.unpack_from('<H',b,pe+20)[0];image=struct.unpack_from('<I',b,pe+52)[0]
def read(va,size):
 for i in range(n):
  at=pe+24+opt+i*40;sizev,rva,raw_size,raw_pos=struct.unpack_from('<IIII',b,at+8)
  if rva<=va-image and va-image+size<=rva+raw_size:return b[raw_pos+va-image-rva:raw_pos+va-image-rva+size]
 raise ValueError('Address outside raw section')
assert list(struct.unpack('<25I',read(0x515b84,100)))==reference['tableWords']
consumer=bytes.fromhex(reference['consumerBytes']);assert read(0x479a38,len(consumer))==consumer
print(json.dumps({'passed':True,'tableWords':25,'tableBase':'0x00515B84','consumer':'0x00479A38','lowDwordMultiplyAndLogicalShift':True}))
