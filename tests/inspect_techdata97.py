#!/usr/bin/env python3
"""Read exact PE descriptor/instruction bytes; never execute the executable."""
import argparse, hashlib, json, struct
from pathlib import Path

EXPECTED='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
def inspect(path):
 data=path.read_bytes();digest=hashlib.sha256(data).hexdigest()
 if digest!=EXPECTED:raise ValueError('Caller executable differs from inspected 1.16.1')
 pe=struct.unpack_from('<I',data,0x3c)[0];optional=pe+24
 if data[pe:pe+4]!=b'PE\0\0':raise ValueError('Invalid PE')
 base=struct.unpack_from('<I',data,optional+28)[0]
 start=optional+struct.unpack_from('<H',data,pe+20)[0];sections=[]
 for i in range(struct.unpack_from('<H',data,pe+6)[0]):
  _,rva,size,raw=struct.unpack_from('<4I',data,start+40*i+8);sections.append((rva,size,raw))
 def read(va,size):
  rva=va-base
  for begin,count,raw in sections:
   if begin<=rva and rva+size<=begin+count:return data[raw+rva-begin:raw+rva-begin+size]
  raise ValueError('Unbacked witness')
 expected=[(0x656248,2),(0x6561f0,2),(0x6563d8,2),(0x656380,2),
           (0x656198,2),(0x6562f8,2),(0x656430,2),(0x6562a0,2),
           (0x656488,1),(0x656350,1),(0x6564b4,1)]
 columns=[];offset=0
 for i,(address,width) in enumerate(expected):
  descriptor=0x5137d8+12*i;actual=struct.unpack('<III',read(descriptor,12))
  if actual!=(address,width,44):raise ValueError('Changed descriptor')
  columns.append(dict(descriptor=f'0x{descriptor:08X}',destination=f'0x{address:08X}',width=width,count=44,fileOffset=offset))
  offset+=width*44
 witnesses=[(0x4ccc9e,'68 ec 28 50 00','Pass techdata filename'),(0x4ccca3,'b8 d8 37 51 00','Select descriptor table'),
            (0x4ccca8,'e8 d3 61 00 00','Call column loader'),(0x4d2ec0,'8b 53 08','Load count'),
            (0x4d2ec3,'0f af 53 04','Multiply count by width'),(0x4d2ed3,'f3 a5','Copy whole DWORDs'),
            (0x4d2eda,'f3 a4','Copy final bytes'),(0x4d2ee4,'83 c3 0c','Advance descriptor'),
            (0x4d2eec,'03 f2','Advance source by column size')]
 evidence=[]
 for address,pattern,meaning in witnesses:
  expectedBytes=bytes.fromhex(pattern);actual=read(address,len(expectedBytes))
  if actual!=expectedBytes:raise ValueError(f'Changed instruction {address:08X}')
  evidence.append(dict(address=f'0x{address:08X}',bytes=actual.hex(),meaning=meaning))
 filename=read(0x5028ec,20).split(b'\0')[0].decode('ascii')
 if filename.lower()!=r'arr\techdata.dat':raise ValueError('Descriptor filename mismatch')
 return dict(passed=True,executableSha256=digest,file=filename,totalBytes=offset,columns=columns,instructionWitnesses=evidence,executed=False)
if __name__=='__main__':
 ap=argparse.ArgumentParser();ap.add_argument('--exe',type=Path,required=True);ap.add_argument('--output',type=Path,required=True);args=ap.parse_args()
 result=inspect(args.exe);args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:result[k] for k in ('passed','totalBytes','executed')}))
