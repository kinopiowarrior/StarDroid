#!/usr/bin/env python3
"""Static retail Bring/trigger-death witnesses; does not execute Windows code."""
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
 (0x515aa4,'70cd4200','Bring condition dispatch'),
 (0x42cd7b,'e8503c0300','Bring resolves current location through 0x4609D0'),
 (0x4609d6,'8a0d80516800b0023ac8750c381548ac68000f8484000000','Bring cache: location or cache-kind change rebuilds counts'),
 (0x460980,'56668b32578bf98bc7e842efffff85c07531f787dc0000000000004075250fb74764f60485804066001075178bc7e84deefffff687dc0000000174078bcfe89dfeffff5f33c05ec3','Complete Bring spatial callback: elevation, hallucination, subunit and completed filters; no order-Die exclusion'),
 (0x4c8926,'c6058051680000','KillAt invalidates trigger count cache'),
 (0x4c8960,'c6058051680000','Kill invalidates trigger count cache'),
 (0x4c88a6,'c6058051680000','RemoveAt invalidates trigger count cache'),
 (0x4c88e0,'c6058051680000','Remove invalidates trigger count cache'),
 (0x4c7ffa,'a1dc71590085c074078bc7e836e30100','Remove mode calls hide at 0x4E6340 before death; Kill skips hiding'),
 (0x4c800a,'8bc7e8ffd6faff','Both modes invoke pending death at 0x475710'),
]
rows=[]
for addr,h,note in witnesses:
 expected=bytes.fromhex(h);actual=read(addr,len(expected));assert actual==expected,(hex(addr),actual.hex(),h);rows.append(dict(address=f'0x{addr:08X}',hex=h,note=note))
a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(dict(analysisVerified=True,executableSha256=sha,executableExecuted=False,witnesses=rows,scope='Bring pending-death spatial consumer only; no change to Command census or invalidation cadence.'),indent=2)+'\n');print('Verified',len(rows),'retail witnesses')
