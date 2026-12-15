#!/usr/bin/env python3
"""Check pinned retail x86 placement query and perimeter bytes without redistributing the executable."""
from pathlib import Path
import argparse,hashlib,json,struct
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);a=p.parse_args()
r=json.loads((ROOT/'tests/eud_placement105_reference.json').read_text());b=a.exe.read_bytes()
assert hashlib.sha256(b).hexdigest()==r['executableSha256'],'Reference executable differs'
pe=struct.unpack_from('<I',b,0x3c)[0];n=struct.unpack_from('<H',b,pe+6)[0];opt=struct.unpack_from('<H',b,pe+20)[0];image=struct.unpack_from('<I',b,pe+52)[0]
def read(va,size):
 for i in range(n):
  at=pe+24+opt+i*40;sizev,rva,raw_size,raw_pos=struct.unpack_from('<IIII',b,at+8)
  if rva<=va-image and va-image+size<=rva+raw_size:return b[raw_pos+va-image-rva:raw_pos+va-image-rva+size]
 raise ValueError('Address outside raw section')
for witness in r['retailFunctionSpans']:
 actual=read(int(witness['address'],16),witness['size'])
 assert hashlib.sha256(actual).hexdigest()==witness['sha256'],witness['meaning']
print('RESULT '+json.dumps(dict(passed=True,executableSha256=r['executableSha256'],witnesses=len(r['retailFunctionSpans']),staticInspectionOnly=True,retailExecution=False)))
