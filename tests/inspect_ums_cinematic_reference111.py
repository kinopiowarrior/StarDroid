#!/usr/bin/env python3
"""Static retail cinematic Escape witnesses; does not execute Windows code."""
from pathlib import Path
import argparse,hashlib,json,struct
p=argparse.ArgumentParser();p.add_argument('--exe',required=True,type=Path);p.add_argument('--output',required=True,type=Path);a=p.parse_args()
b=a.exe.read_bytes();sha=hashlib.sha256(b).hexdigest();assert sha=='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
pe=struct.unpack_from('<I',b,60)[0];n=struct.unpack_from('<H',b,pe+6)[0];opt=struct.unpack_from('<H',b,pe+20)[0];base=struct.unpack_from('<I',b,pe+52)[0];secs=[]
for i in range(n):
 s=pe+24+opt+i*40;vsize,rva,size,off=struct.unpack_from('<IIII',b,s+8);secs.append((rva,size,off))
def read(va,num):
 for rv,sz,off in secs:
  if rv<=va-base and va-base+num<=rv+sz:return b[off+va-base-rv:off+va-base-rv+num]
 raise ValueError('Unmapped reference address')
witnesses=[
 (0x4F36DD,'e87e50f9ff85c0741466837e081b757be8ae66f9ff','Actual Escape handler calls pause/single-player guard before skip'),
 (0x488760,'a1c409650085c0740fa0b4f0570084c07506b801000000c333c0c3','Cinematic eligibility: scenario Pause Game active, multiplayer false'),
 (0x489DA0,'a0b4f0570033d23ac20f85c200000066833d44f25700200f83b4000000','Skip routine rejects multiplayer and Campaign Index >=32'),
 (0x489DF0,'8b8748090000a801746da840756983c810898748090000','Only running bit0x01 and unlocked bit0x40 triggers acquire skip bit0x10'),
 (0x489E0C,'8891b809650089148d8009650066c705a00965000100','Clear only this owner shared wait/timer; request next trigger pass'),
 (0x489E22,'e8c977f7ff','Cinematic presentation/scroll cleanup call'),
 (0x489E3B,'c7054cac680000000000e8b6c1f8ff','Clear portrait identity and stop portrait presentation'),
 (0x4DBFD4,'66a344f257008b049580c05900','Selected campaign index stored at 0x57F244 and used to index mission paths'),
 (0x4BF5E4,'66891544f25700','Non-campaign scenario loading resets Campaign Index to zero'),
 (0x5122A0,'a0fc4f0020fc4f0018fd4f00e8fd4f0090fd4f0078fe4f00','Base and expansion campaign-table pointers, each indexed by race'),
 (0x4C5000,'a1ac09650083a048090000bfb801000000c3','Enable Debug Mode clears trigger lock0x40'),
 (0x4C5020,'a1ac09650083884809000040b801000000c3','Disable Debug Mode sets trigger lock0x40'),
]
campaign_tables=[]
for table in (0x5122A0,0x5122AC):
 indices=[]
 for pointer in struct.unpack('<III',read(table,12)):
  for entry in range(32):
   title,mission,cinematic,race,hidden=struct.unpack('<HHHBB',read(pointer+entry*8,8))
   if not mission:break
   if not cinematic:indices.append(mission)
 assert (all(1<=i<32 for i in indices) if table==0x5122A0 else all(32<=i<=64 for i in indices))
 campaign_tables.append(dict(address=hex(table),playableIndices=sorted(indices),allowsCinematicSkip=table==0x5122A0))
rows=[]
for addr,h,note in witnesses:
 expected=bytes.fromhex(h);actual=read(addr,len(expected));assert actual==expected,(hex(addr),actual.hex(),h);rows.append(dict(address=f'0x{addr:08X}',hex=h,note=note))
a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(dict(build=111,passed=True,analysisVerified=True,executableSha256=sha,executableExecuted=False,sourceSha256={str(Path(__file__).relative_to(Path(__file__).resolve().parents[1])):hashlib.sha256(Path(__file__).read_bytes()).hexdigest()},witnesses=rows,campaignTables=campaign_tables,scope='Ordinary single-player paused cinematic Escape; authored skip locks and per-owner shared Wait. Static instruction witnesses; no Windows execution.'),indent=2)+'\n');print('Verified',len(rows),'retail cinematic witnesses')
