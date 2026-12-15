#!/usr/bin/env python3
"""Inspect exact retail brightness/shield instructions; never execute the PE."""
from pathlib import Path
import argparse,hashlib,json,struct
EXPECTED='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
def inspect(path):
 data=path.read_bytes();digest=hashlib.sha256(data).hexdigest()
 if digest!=EXPECTED:raise ValueError('Expected the verified caller-owned1.16.1 executable')
 pe=struct.unpack_from('<I',data,0x3c)[0];opt=pe+24;base=struct.unpack_from('<I',data,opt+28)[0]
 start=opt+struct.unpack_from('<H',data,pe+20)[0];sections=[]
 for i in range(struct.unpack_from('<H',data,pe+6)[0]):
  vs,rva,size,offset=struct.unpack_from('<4I',data,start+40*i+8);sections.append((rva,size,offset))
 def read(va,n):
  for rva,size,offset in sections:
   delta=va-base-rva
   if 0<=delta and delta+n<=size:return data[offset+delta:offset+delta+n]
  raise ValueError('Address is not file-backed: '+hex(va))
 witnesses=[
  (0x47fc75,'8a1d9c7a6500','Read GameBrightness as one byte'),
  (0x47fc98,'8ac3d0e8','Halve original raw brightness byte for explored terrain'),
  (0x47fca0,'8845ff','Keep the half-level separately'),
  (0x47fd2d,'8a4dff8808','Store the half-level on explored tiles'),
  (0x47fd34,'8818','Store raw brightness on visible tiles'),
  (0x4809aa,'c6059c7a65001f','Initialize brightness to31'),
  (0x4026d0,'0fb748648a91b047660084d27414','Read raw per-type shield byte and test nonzero'),
 ]
 for address,hexbytes,meaning in witnesses:
  if read(address,len(bytes.fromhex(hexbytes)))!=bytes.fromhex(hexbytes):raise ValueError('Witness mismatch at '+hex(address))
 return dict(build=97,passed=True,executableExecuted=False,executableSha256=digest,
  witnesses=[dict(address=hex(a),bytes=b,meaning=m) for a,b,m in witnesses],
  primaryReferences=['https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/GameBrightness.md'],
  limits=['Static instruction evidence, not a Windows runtime test.','The native renderer independently bounds each resulting dark.pcx level; out-of-range palette memory is never accessed.'])
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('--report',type=Path,required=True);a=p.parse_args();report=inspect(a.executable)
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report))
