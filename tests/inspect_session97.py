#!/usr/bin/env python3
"""Verify session/clock PE witnesses as data; never execute the executable."""
import argparse,hashlib,json,struct
from pathlib import Path
EXPECTED='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
def inspect(path,eevee=None):
 data=path.read_bytes();digest=hashlib.sha256(data).hexdigest()
 if digest!=EXPECTED:raise ValueError('Caller executable differs from inspected 1.16.1')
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
 def string(va):
  out=bytearray()
  for i in range(256):
   c=read(va+i,1)[0]
   if not c:return out.decode('ascii')
   out.append(c)
  raise ValueError('Import name too long')
 imports=struct.unpack_from('<I',data,opt+104)[0];clockImport=None
 for i in range(256):
  desc=struct.unpack('<5I',read(base+imports+20*i,20))
  if not any(desc):break
  original,_,_,name,first=desc
  for j in range(4096):
   thunk=struct.unpack('<I',read(base+(original or first)+4*j,4))[0]
   if not thunk:break
   if base+first+4*j==0x4fe0c4:
    if thunk&0x80000000:raise ValueError('Clock import is ordinal')
    clockImport={'dll':string(base+name),'name':string(base+thunk+2),'iat':'0x004FE0C4'}
 if not clockImport or clockImport['name']!='GetTickCount':raise ValueError('Clock import differs')
 patterns=[
  (0x4de9d5,'b9 23 00 00 00','Read GameData as35 DWORDs plus one byte'),
  (0x4de9da,'be 44 0f 6d 00','GameData source begins at replay header +20'),
  (0x4dea19,'bf 44 0f 6d 00','GameData restore targets replay header +20'),
  (0x4d931b,'89 0d 84 ce 51 00','Initialize sixth frames-per-turn entry'),
  (0x4d9327,'83 e9 04','Walk backward through seven speed entries'),
  (0x4d932e,'8b b9 f4 24 51 00','Read corresponding frame interval'),
  (0x4d9334,'0f af fe','Multiply interval by provider turn rate'),
  (0x4d9339,'b8 e8 03 00 00','Compute frames per second from1000ms'),
  (0x4d933e,'f7 f7','Divide1000 by provider/interval product'),
  (0x4d9342,'89 81 8c ce 51 00','Store frames-per-turn entry'),
  (0x4d934a,'c7 81 8c ce 51 00 01 00 00 00','Clamp single-player or rounded-zero entry toone'),
  (0x4d962b,'8b 04 95 70 ce 51 00','ProgressTurns reads speed-indexed batch length'),
  (0x4d9632,'a3 a0 ce 51 00','Store frames remaining before next network turn'),
  (0x4d9260,'ff 15 c4 e0 4f 00','Call GetTickCount'),
  (0x4d9266,'f7 d0 40','Negate returned uint32 tick count'),
  (0x4d9269,'a3 8c ce 51 00','Store negative wall-clock value'),
  (0x4d98c2,'8b 0d 8c ce 51 00','Load previous negative wall-clock value'),
  (0x4d98c8,'03 4d f4','Add latest GetTickCount result to measure elapsed time'),
  (0x4d98cb,'83 f9 0a','Compare elapsed time with10ms'),
  (0x4d98d8,'89 15 8c ce 51 00','Refresh negative tick value')]
 witnesses=[]
 for address,pattern,meaning in patterns:
  expected=bytes.fromhex(pattern);actual=read(address,len(expected))
  if actual!=expected:raise ValueError(f'Changed instruction {address:08X}')
  witnesses.append(dict(address=f'0x{address:08X}',bytes=actual.hex(),meaning=meaning))
 result=dict(passed=True,executableSha256=digest,executed=False,clockImport=clockImport,instructionWitnesses=witnesses,
  virtualClock='Port projection is negative uint32(current_frame *42ms); it is not exact host wall-clock emulation.')
 if eevee:
  payload=eevee.read_bytes();address=0x1945cb3c;nodes=[];output=None
  for bit in range(31,-1,-1):
   at=address-0x191943c8
   if at<0 or at+392>len(payload):raise ValueError('Bit reader outside payload')
   cond=struct.unpack_from('<IIIHBBBBH',payload,at+8)
   first=struct.unpack_from('<IIIIIIHBBBBH',payload,at+328)
   second=struct.unpack_from('<IIIIIIHBBBBH',payload,at+360)
   if not(cond[1]==13 and cond[2]==1<<bit and cond[4:6]==(0,15) and first[4]==13 and first[5]==1<<bit and first[7:9]==(45,9) and second[5]==1<<bit and second[7:9]==(45,8)):
    raise ValueError('Actual Eevee bit-reader shape differs')
   destination=(0x58a364+4*second[4]+48*second[6])&0xffffffff
   if output is not None and output!=destination:raise ValueError('Bit reader changed output')
   output=destination;nodes.append(f'0x{address:08X}');address=struct.unpack_from('<I',payload,at+4)[0]
  result['eevee']=dict(stringsSha256=hashlib.sha256(payload).hexdigest(),bitReaderNodes=nodes,resultAddress=f'0x{output:08X}',
   limitation='This proves the actual full-word destructive read, not every later self-modifying consumer or real-time expectation.')
 return result
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--eevee-strings',type=Path);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 report=inspect(a.exe,a.eevee_strings);a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:report[k] for k in ('passed','clockImport','executed')}))
