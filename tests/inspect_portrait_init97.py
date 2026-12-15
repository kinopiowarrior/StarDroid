#!/usr/bin/env python3
"""Verify portrait initialization data/code witnesses without executing the PE."""
import argparse,hashlib,json,struct
from pathlib import Path
EXPECTED='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
def inspect(path):
 data=path.read_bytes();digest=hashlib.sha256(data).hexdigest()
 if digest!=EXPECTED:raise ValueError('Caller executable differs from inspected 1.16.1')
 pe=struct.unpack_from('<I',data,0x3c)[0];optional=pe+24
 if data[pe:pe+4]!=b'PE\0\0':raise ValueError('Invalid PE')
 base=struct.unpack_from('<I',data,optional+28)[0];start=optional+struct.unpack_from('<H',data,pe+20)[0];sections=[]
 for i in range(struct.unpack_from('<H',data,pe+6)[0]):
  _,rva,size,raw=struct.unpack_from('<4I',data,start+40*i+8);sections.append((rva,size,raw))
 def read(va,size):
  rva=va-base
  for begin,count,raw in sections:
   if begin<=rva and rva+size<=begin+count:return data[raw+rva-begin:raw+rva-begin+size]
  raise ValueError('Unbacked witness')
 ids=struct.unpack('<4H',read(0x51521c,8))
 if ids!=(38,17,60,0):raise ValueError('Initial portrait data differs')
 witnesses=[
  (0x45e770,'c7 40 26 00 00 00 00','Initialization clears associated unit pointer'),
  (0x45e77e,'66 8b 14 4d 1c 52 51 00','Read race-indexed uint16 initial portrait'),
  (0x45e786,'66 89 50 24','Copy initial ID into BinDlg graphic field'),
  (0x504918,'90 ee 45 00','Portrait dialog event table references 45EE90'),
  (0x45eefb,'c7 46 26 00 00 00 00','Reachable initialization clears associated unit pointer'),
  (0x45ef09,'66 8b 14 4d 1c 52 51 00','Reachable init reads race-indexed table'),
  (0x45ef1f,'66 89 56 24','Copy ID into reachable dialog graphic field'),
  (0x45ef23,'c7 46 2e 50 e6 45 00','Install portrait movie-buffer draw handler'),
  (0x45e656,'a1 24 52 51 00','Draw checks global portrait-video mode separately'),
  (0x45e6a0,'b9 80 ac 68 00','Draw uses the separate movie buffer descriptor'),
  (0x45ea52,'66 81 fb ff ff','Active portrait loader recognizes FFFF sentinel'),
  (0x45ea62,'66 89 5e 24','Hidden sentinel assigned to active graphic'),
  (0x45ebeb,'66 c7 46 24 ff ff','No selected unit directly clears the active graphic'),
  (0x45ecae,'66 c7 46 24 ff ff','Transmission completion with no selection clears graphic'),
  (0x45effd,'66 8b 04 45 88 2f 66 00','Talking portrait uses units.dat portrait IDs separately'),
  (0x45edf7,'66 8b 04 45 88 2f 66 00','Trigger portrait uses units.dat portrait IDs separately')]
 evidence=[]
 for address,pattern,meaning in witnesses:
  expected=bytes.fromhex(pattern);actual=read(address,len(expected))
  if actual!=expected:raise ValueError(f'Changed instruction {address:08X}')
  evidence.append(dict(address=f'0x{address:08X}',bytes=actual.hex(),meaning=meaning))
 return dict(passed=True,executableSha256=digest,executed=False,address='0x0051521C',raceIds=list(ids[:3]),padding=ids[3],instructionWitnesses=evidence,
  conclusion='Initialization table; changing it does not overwrite an active selected-unit or transmission portrait.')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 report=inspect(a.exe);a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:report[k] for k in ('passed','raceIds','executed')}))
