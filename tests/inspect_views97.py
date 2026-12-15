#!/usr/bin/env python3
"""Inspect caller PE image DAT descriptors and camera WORDs without execution."""
import argparse, hashlib, json, struct
from pathlib import Path
EXPECTED='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
def inspect(path):
 data=path.read_bytes();digest=hashlib.sha256(data).hexdigest()
 if digest!=EXPECTED:raise ValueError('Executable differs from inspected caller1.16.1')
 pe=struct.unpack_from('<I',data,0x3c)[0];optional=pe+24
 if data[pe:pe+4]!=b'PE\0\0':raise ValueError('Invalid PE')
 base=struct.unpack_from('<I',data,optional+28)[0];start=optional+struct.unpack_from('<H',data,pe+20)[0];sections=[]
 for i in range(struct.unpack_from('<H',data,pe+6)[0]):
  at=start+40*i;virtual,rva,raw_size,raw=struct.unpack_from('<4I',data,at+8)
  sections.append(dict(name=data[at:at+8].split(b'\0')[0].decode(),rva=rva,virtual=virtual,rawSize=raw_size,raw=raw))
 def read(va,count):
  for section in sections:
   offset=va-base-section['rva']
   if 0<=offset and offset+count<=section['rawSize']:return data[section['raw']+offset:section['raw']+offset+count]
  raise ValueError('Witness has no file backing')
 columns=[];offset=0
 expected=[(0x668aa0,4),(0x66e860,1),(0x66c150,1),(0x66d4d8,1),(0x667718,1),(0x669e28,1),(0x669a40,1),
           (0x66ec48,4),(0x66c538,4),(0x66b1b0,4),(0x66a210,4),(0x667b00,4),(0x666778,4),(0x66d8c0,4)]
 for i,(destination,width) in enumerate(expected):
  address=0x514010+12*i
  if struct.unpack('<III',read(address,12))!=(destination,width,999):raise ValueError('Changed image descriptor')
  columns.append(dict(descriptor=f'0x{address:08X}',destination=f'0x{destination:08X}',width=width,count=999,fileOffset=offset));offset+=999*width
 witnesses=[(0x4d7457,'b8 10 40 51 00','Select images descriptor table'),
  (0x49c040,'66 a1 d0 f1 57 00','Read packed camera x tile as WORD'),(0x49c053,'66 8b 0d d2 f1 57 00','Read packed camera y tile as WORD'),
  (0x49c065,'66 a3 98 84 62 00','Store x cache WORD'),(0x49c06b,'66 89 0d ac 84 62 00','Store y cache WORD'),
  (0x49c15f,'66 ff 05 98 84 62 00','Increment x cache WORD'),(0x49c23c,'66 a3 98 84 62 00','Decremented x stored as WORD'),
  (0x49c31f,'66 ff 05 ac 84 62 00','Increment y cache WORD'),(0x49c3ff,'66 a3 ac 84 62 00','Decremented y stored as WORD'),
  (0x4eec48,'66 a3 ac 84 62 00','Reset y cache low WORD'),(0x4eec4e,'66 a3 98 84 62 00','Reset x cache low WORD')]
 evidence=[]
 for address,pattern,meaning in witnesses:
  actual=read(address,len(bytes.fromhex(pattern)))
  if actual!=bytes.fromhex(pattern):raise ValueError(f'Changed instruction {address:X}')
  evidence.append(dict(address=f'0x{address:08X}',bytes=actual.hex(),meaning=meaning))
 padding=[];text=next(s for s in sections if s['name']=='.text');code=data[text['raw']:text['raw']+text['rawSize']]
 for address in (0x62849a,0x6284ae):
  section=next(s for s in sections if s['rva']<=address-base and address-base+2<=s['rva']+s['virtual'])
  zero=address-base-section['rva']>=section['rawSize'];hits=code.count(struct.pack('<I',address))
  if not zero or hits:raise ValueError('Padding backing/reference assumption differs')
  padding.append(dict(address=f'0x{address:08X}',bytes=2,loaderZeroFilled=zero,exactAbsoluteOperandsInText=hits,
   limitation='Does not infer arbitrary indirect writes or foreign EUD persistent modifications.'))
 return dict(passed=True,executableSha256=digest,executed=False,imagesDatBytes=offset,columns=columns,instructionWitnesses=evidence,cameraHighWords=padding)
if __name__=='__main__':
 ap=argparse.ArgumentParser();ap.add_argument('--exe',type=Path,required=True);ap.add_argument('--output',type=Path,required=True);args=ap.parse_args()
 result=inspect(args.exe);args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:result[k] for k in ('passed','imagesDatBytes','executed')}))
