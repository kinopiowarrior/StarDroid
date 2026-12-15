#!/usr/bin/env python3
"""Identify the retail movement/path/search instructions used by the Keys diagnosis."""
from pathlib import Path
import argparse,hashlib,json,struct
p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path);a=p.parse_args()
r=json.loads(Path(__file__).with_name('eud_keys106_reference.json').read_text());b=a.exe.read_bytes()
assert hashlib.sha256(b).hexdigest()==r['executableSha256'],'Reference executable differs'
pe=struct.unpack_from('<I',b,0x3c)[0];n=struct.unpack_from('<H',b,pe+6)[0];opt=struct.unpack_from('<H',b,pe+20)[0];image=struct.unpack_from('<I',b,pe+52)[0]
def read(va,size):
 for i in range(n):
  at=pe+24+opt+i*40;sizev,rva,raw_size,raw_pos=struct.unpack_from('<IIII',b,at+8)
  if rva<=va-image and va-image+size<=rva+raw_size:return b[raw_pos+va-image-rva:raw_pos+va-image-rva+size]
 raise ValueError('Address outside raw section')
for x in r['retailFunctionSpans']:assert hashlib.sha256(read(int(x['address'],16),x['size'])).hexdigest()==x['sha256'],x['meaning']
report=dict(testedBuild=106,passed=True,spanCount=len(r['retailFunctionSpans']),staticInspectionOnly=True,retailExecution=False,
    executableSha256=r['executableSha256'],retailFunctionSpans=r['retailFunctionSpans'],
    sourceSha256={str(Path('tests')/p.name):hashlib.sha256(p.read_bytes()).hexdigest() for p in (Path(__file__),Path(__file__).with_name('eud_keys106_reference.json'))},
    scope='Static verification of retained placement/search and new path-boundary/directional-collision witnesses; no retail execution or complete movement parity claim.')
if a.output:a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps({k:report[k] for k in ('testedBuild','passed','spanCount','staticInspectionOnly','retailExecution')}))
