#!/usr/bin/env python3
"""Verify image16 pixel-table witnesses in a caller-supplied reference PE; never execute it."""
from pathlib import Path
import argparse, datetime, hashlib, json, struct
from inspect_eud_data99 import Image, EXE_SHA

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True)
 p.add_argument('--output',type=Path,default=Path(__file__).resolve().parents[1]/'validation/eud-hallucination-reference103.json');a=p.parse_args()
 raw=a.reference.read_bytes();assert hashlib.sha256(raw).hexdigest()==EXE_SHA,'Reference PE differs';pe=Image(raw)
 witnesses=[
 (0x5125a0+16*12,'1000000010524d00a0514d00','Image16 table entry: id, nonflipped handler, flipped handler'),
 (0x4d522f,'8b7510c1e60881c6c8e45200','Nonflipped handler selects256-byte row using coloringData'),
 (0x4d523b,'b940000000bfc1cd5000f3a5','Nonflipped handler copies256 bytes into the normal pixel-remap table'),
 (0x4d5253,'e86659f3ff','Nonflipped handler invokes normal GRP draw40ABBE'),
 (0x4d5258,'b9400000008db500ffffffbfc1cd5000f3a5','Nonflipped handler restores original remap table after drawing'),
 (0x4d51bf,'8b7510c1e60881c6c8e45200','Flipped handler selects the same shift-table row'),
 (0x4d51e3,'e8786df3ff','Flipped handler invokes normal flipped GRP draw40BF60'),
 (0x4d6d46,'685c1f5000','Tileset loader refers to shift.pcx format string'),
 (0x4d6d61,'680001000068c8e45200','Tileset loader fills256-byte shift-table destination'),
 (0x501f5c,b'Tileset\\%s\\shift.pcx\0'.hex(),'Original shift-table resource path'),
 (0x40ac9e,'8a98c1cd5000','Literal opaque pixel indexes normal remap table'),
 (0x40acc1,'8a80c1cd5000','Repeated opaque pixel indexes normal remap table')]
 result=[]
 for address,expected,meaning in witnesses:
  actual=pe.bytes(address,len(bytes.fromhex(expected))).hex();assert actual==expected,hex(address)+' witness changed'
  result.append(dict(address=hex(address),bytes=actual,meaning=meaning))
 assert pe.bytes(0x52e4c8,256)==bytes(256),'Expected initially zero-filled palette'
 report=dict(build=103,testedBuild=103,passed=True,staticOnly=True,referenceExecutableRun=False,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),referenceSha256=EXE_SHA,inspectorSha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
  primarySource='https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/image.h',
  tableSource='https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets.h',witnesses=result,
  limits=['Confirms modifier16 selector0 remap and asset loading; higher selectors cross into unrelated process memory.','No reference executable execution or completed community-map playthrough.'])
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n');print('PASS',len(witnesses),'retail image16 instruction/data witnesses')
if __name__=='__main__': main()
