#!/usr/bin/env python3
"""Verify static retail Center View witnesses without executing Windows code."""
from pathlib import Path
import argparse,hashlib,json,struct
p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,default=Path(__file__).resolve().parents[1]/'validation/ums-center-reference111.json');a=p.parse_args()
b=a.exe.read_bytes();sha=hashlib.sha256(b).hexdigest();assert sha=='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
pe=struct.unpack_from('<I',b,60)[0];n=struct.unpack_from('<H',b,pe+6)[0];opt=struct.unpack_from('<H',b,pe+20)[0];base=struct.unpack_from('<I',b,pe+52)[0];secs=[]
for i in range(n):
 s=pe+24+opt+i*40;vsize,rva,size,off=struct.unpack_from('<IIII',b,s+8);secs.append((rva,size,off))
def read(va,size):
 for rv,sz,off in secs:
  if rv<=va-base and va-base+size<=rv+sz:return b[off+va-base-rv:off+va-base-rv+size]
 raise ValueError('Unmapped reference address')
witnesses=[
 (0x4C6DE3,'8a0784c074323cff772e8b0dc409650085c97524','Center View reads location low byte, ignores zero and paused game'),
 (0x4C6E07,'80f901740f80f903740a80f904740580f9077507','Controller exclusions: computer1, rescue3, unused4, neutral7'),
 (0x4C6E22,'8a0db4f0570084c95674533b15842651007543','Multiplayer branches to immediate local-view jump'),
 (0x4C6E80,'8a8ab809650084c90f85d80000008a4f1cf6c101741380e1fe884f1ce88f7cfbff','Shared Wait blocks first; completed action clears its pending bit and scroll lock'),
 (0x4C6EF7,'81e9400100002dc8000000','Location midpoint becomes classic640x400 viewport origin'),
 (0x4C6F1B,'8d8a7ffdffff','Horizontal bound is map width minus641'),
 (0x4C6F3A,'8d826ffeffff','Vertical bound is map height minus401'),
 (0x4C6F40,'68a0944800e8267cfbff','Start scrolling with shared-Wait completion callback'),
 (0x4C6F50,'804f1c01c682b809650001c7049580096500ffffffff','Mark action pending; claim owner shared Wait with timer-1'),
 (0x47EB76,'a1a48a650085c0578bf97402ffd0','Starting a replacement scroll invokes any previous callback'),
 (0x47EB87,'83e7f883e6f8893dbc8a65005f8935a08a6500c605c08a650001a3a48a6500','Align target to8pixels and retain lock/callback'),
 (0x47EAE6,'8b100fb692923b51003bd17610','Decelerate against horizontal remaining distance using row6'),
 (0x47EB07,'8b080fb691923b51003bd67612','Decelerate against vertical remaining distance using same row'),
 (0x47F1E8,'a1dc636d0083f806739d40eb95','Increment acceleration index up to6'),
 (0x47F27F,'8b158c8462003b15bc8a65007522a1a88462003b05a08a65007515a1a48a650085c07402ffd0','Invoke callback on both-axis arrival'),
 (0x4894A0,'a18426510033c98888b8096500890c858009650066c705a00965000100c3','Arrival clears local owner Wait/timer and requests next trigger pass'),
 (0x4D98C2,'8b0d8cce5100034df483f90a76178b55f4f7d283c20189158cce5100e8fd57faff','Retail scroll loop is scheduled outside simulation after more than10milliseconds'),
]
rows=[]
for addr,h,note in witnesses:
 expected=bytes.fromhex(h);actual=read(addr,len(expected));assert actual==expected,(hex(addr),actual.hex(),h);rows.append(dict(address=f'0x{addr:08X}',hex=h,note=note))
curve=list(read(0x513B92,7));assert curve==[0,8,24,32,40,56,64]
root=Path(__file__).resolve().parents[1];sources=[Path(__file__),root/'patches/native-ums-center111.patch']
a.output.parent.mkdir(parents=True,exist_ok=True)
a.output.write_text(json.dumps(dict(build=111,passed=True,analysisVerified=True,executableSha256=sha,executableExecuted=False,sourceSha256={str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in sources},witnesses=rows,scrollCurve=curve,curveAddress='0x00513B92',scope='Static classic Center View contract. Port uses deterministic42ms frames with10ms substeps and resets acceleration per action; it does not reproduce Windows wall-clock cadence or inherited manual-scroll acceleration.'),indent=2)+'\n')
print('Verified',len(rows),'retail Center View witnesses and seven-entry curve')
