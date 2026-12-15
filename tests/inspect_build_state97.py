#!/usr/bin/env python3
"""Verify build-menu requirement dispatch/returns in a supplied PE; never execute it."""
import argparse,hashlib,json,struct
from pathlib import Path
EXPECTED='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
def inspect(path):
 data=path.read_bytes();digest=hashlib.sha256(data).hexdigest()
 if digest!=EXPECTED:raise ValueError('Not the inspected 1.16.1 executable')
 pe=struct.unpack_from('<I',data,0x3c)[0];opt=pe+24
 if data[pe:pe+4]!=b'PE\0\0':raise ValueError('Invalid PE')
 base=struct.unpack_from('<I',data,opt+28)[0];start=opt+struct.unpack_from('<H',data,pe+20)[0];sections=[]
 for i in range(struct.unpack_from('<H',data,pe+6)[0]):
  _,rva,size,raw=struct.unpack_from('<4I',data,start+40*i+8);sections.append((rva,size,raw))
 def read(va,size):
  rva=va-base
  for begin,count,raw in sections:
   if begin<=rva and rva+size<=begin+count:return data[raw+rva-begin:raw+rva-begin+size]
  raise ValueError('Unbacked witness')
 targets={0xff02:0x46e4db,0xff03:0x46e51b,0xff04:0x46e35e,0xff05:0x46e3c7,
          0xff07:0x46e396,0xff08:0x46e3da,0xff09:0x46e3fe,0xff0a:0x46e411,
          0xff0b:0x46e424,0xff0c:0x46e4c7,0xff0e:0x46e43b,0xff10:0x46e48d,
          0xff11:0x46e4a1,0xff22:0x46e679,0xff23:0x46e68e,0xff24:0x46e34b,
          0xff25:0x46e320,0xff26:0x46e4b4}
 cases=[]
 for op in range(0xff02,0xff27):
  index=read(0x46e710+op-0xff02,1)[0];target=struct.unpack('<I',read(0x46e6c4+4*index,4))[0]
  if target!=targets.get(op,0x46e53e):raise ValueError('Changed build predicate dispatch')
  cases.append(dict(opcode=hex(op),target=hex(target),supported=op in targets))
 signatures=[(0x46e31a,'24 8d c4 e6 46 00','Bounded opcode dispatch'),
             (0x46e5be,'83 c8 ff','Wrong producer returns disabled'),
             (0x46e5d3,'83 c8 ff','Missing technology returns disabled'),
             (0x46e5e8,'33 c0','Classic expansion failure returns hidden'),
             (0x46e603,'83 c8 ff','Missing addon returns disabled'),
             (0x46e618,'33 c0','Ungrounded producer returns hidden'),
             (0x46e640,'33 c0','Busy producer returns hidden'),
             (0x46e654,'83 c8 ff','Not-burrowed requirement returns disabled'),
             (0x46e670,'33 c0','Existing addon hides incompatible command'),
             (0x46e684,'83 c8 ff','Explicit disabled result'),
             (0x46e699,'33 c0','Explicit hidden result'),
             (0x46e6ad,'83 c8 ff','Missing prerequisite group returns disabled'),
             (0x46e6b8,'b8 01 00 00 00','Successful program returns enabled')]
 evidence=[]
 for address,pattern,meaning in signatures:
  expected=bytes.fromhex(pattern);actual=read(address,len(expected))
  if actual!=expected:raise ValueError('Changed instruction at '+hex(address))
  evidence.append(dict(address=hex(address),bytes=actual.hex(),meaning=meaning))
 return dict(build=97,passed=True,executableSha256=digest,executed=False,cases=cases,instructions=evidence)
if __name__=='__main__':
 parser=argparse.ArgumentParser();parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--output',type=Path,required=True);a=parser.parse_args()
 result=inspect(a.exe);a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n')
 print(json.dumps(dict(passed=True,cases=len(result['cases']),instructions=len(result['instructions']),executed=False)))
