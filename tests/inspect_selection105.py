#!/usr/bin/env python3
"""Pinned classic SelectionCircle13 draw consumer; retail is never executed."""
from pathlib import Path
import argparse,json
from inspect_eud_data99 import Image,EXE_SHA,need,sha
WITNESSES=[
 (0x51263c,'0d00000090534d0090534d00','Modifier13 both horizontal orientations dispatch to4D5390'),
 (0x4d5393,'0fb64510','Only lowBYTE of coloringData selects the selection palette'),
 (0x4d5398,'8b1cc5b84052008b04c5bc405200','Two DWORDs select an eight-byte row at5240B8+selector*8'),
 (0x4d53a7,'8b35c2cd5000578b3dc6cd5000','Original normal-remap entries1..8 are saved'),
 (0x4d53b4,'a3c6cd5000','Second selected DWORD replaces remap entries5..8'),
 (0x4d53c3,'891dc2cd5000e8f057f3ff','First selected DWORD replaces entries1..4 and calls nonflipped normalGRP blitter'),
 (0x4d53ce,'893dc6cd50005f8935c2cd5000','Both original normal-remap DWORDs are restored after drawing'),
 (0x40ac9e,'8a98c1cd5000','Literal pixels index the normal remap whose base is50CDC1'),
 (0x40acc1,'8a80c1cd5000','Repeated pixels index the same normal remap'),
 (0x40acd3,'80e27f2bda790203d303fa','Transparent runs advance destination without writing pixels'),
 (0x498c53,'8a460ae8852400000fb6c08b0cc5761d58008b14c57a1d5800','Sprite owner color selects the eight-byte current team palette'),
 (0x498c71,'890dc9cd50008915cdcd5000','Per-sprite team palette occupies normal-remap indices8..15'),
 (0x4d7467,'6a006a006a006a1868b84052006a0068241f5000e8d48cf3ff','Loader supplies24 bytes from namedPCX into5240B8'),
 (0x501f24,'67616d655c7473656c6563742e70637800','Loaded source is game/tselect.pcx'),
]
def source_hashes():
 here=Path(__file__).resolve().parent
 return {'tests/'+name:sha((here/name).read_bytes())for name in ['inspect_selection105.py','inspect_eud_data99.py']}
def main():
 p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();before=source_hashes();raw=a.exe.read_bytes();need(sha(raw)==EXE_SHA,'Wrong pinned retail executable');image=Image(raw);rows=[]
 for address,expected,meaning in WITNESSES:
  actual=image.bytes(address,len(bytes.fromhex(expected))).hex();need(actual==expected,'Witness differs at '+hex(address));rows.append(dict(address=hex(address),bytes=actual,meaning=meaning))
 stable=before==source_hashes();unchanged=sha(a.exe.read_bytes())==EXE_SHA
 r=dict(build=105,testedBuild=105,passed=stable and unchanged,staticOnly=True,referenceExecutableRun=False,referenceSha256=EXE_SHA,sourceSha256=before,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,witnesses=rows,
  primarySource='https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/image.h',
  limits=['Only three eight-byte rows are contained in tselect.pcx; other selectors require unrelated process memory.','Static instruction witnesses are not a retail gameplay or framebuffer differential run.'])
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(r,indent=2)+'\n');print(json.dumps(dict(passed=r['passed'],witnesses=len(rows))));return not r['passed']
if __name__=='__main__':raise SystemExit(main())
