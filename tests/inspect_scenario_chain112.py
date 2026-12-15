#!/usr/bin/env python3
"""Check compact static retail1161 SetNextScenario path witnesses, without executing it."""
from pathlib import Path
import argparse,datetime,hashlib,json,struct
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args()
raw=a.exe.read_bytes();sha=hashlib.sha256(raw).hexdigest();assert sha=='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
pe=struct.unpack_from('<I',raw,0x3c)[0];assert raw[pe:pe+4]==b'PE\0\0'
sections=struct.unpack_from('<H',raw,pe+6)[0];optional_size=struct.unpack_from('<H',raw,pe+20)[0];base=struct.unpack_from('<I',raw,pe+24+28)[0];table=pe+24+optional_size
witnesses=[(0x4DC24C,'6a5c','last separator backslash'),(0x4DC24F,'e8dc02f3ff','strrchr call'),(0x4DC260,'6846f25700','next-scenario text address'),(0x4DC26C,'c6400100','truncate after directory separator'),(0x4DC270,'e8073ef3ff','append authored text'),(0x4DC28A,'e801c3fcff','load assembled scenario path'),(0x4CC11E,'56','push unchanged filename'),(0x4CC11F,'e88e3ff4ff','archive open import')]
def offset(va):
 rva=va-base
 for i in range(sections):
  at=table+40*i;virtual_size,address,size,pointer=struct.unpack_from('<IIII',raw,at+8)
  if address<=rva<address+max(virtual_size,size):return pointer+rva-address
 raise ValueError('Address not found')
rows=[]
for va,expected,purpose in witnesses:
 at=offset(va);actual=raw[at:at+len(bytes.fromhex(expected))].hex();assert actual==expected,(hex(va),actual,expected)
 rows.append(dict(va=hex(va),fileOffset=at,bytes=actual,purpose=purpose))
report=dict(build=112,passed=True,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourceSha256={'tests/inspect_scenario_chain112.py':hashlib.sha256(Path(__file__).read_bytes()).hexdigest()},inputSha256={str(a.exe.resolve()):sha},referenceSha256=sha,witnesses=rows,scope='Static PE bytes for the reviewed retail single-player UMS next-scenario path concatenation and unchanged filename archive-open chain. These witnesses support the control-flow review; no original executable was run and no extension-append behavior is emulated.',scriptSha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest())
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print('PASS 8 static SetNextScenario path witnesses')
