#!/usr/bin/env python3
"""Pin static1.16.1 button consumer and command bytes; never execute the PE."""
from pathlib import Path
import argparse,json,hashlib
p=argparse.ArgumentParser();p.add_argument('--reference',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();raw=a.reference.read_bytes()
sha=hashlib.sha256(raw).hexdigest();assert sha=='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
witnesses=[
(0x4591f5,'8b7904','selected BUTTONSET supplies its own data pointer'),
(0x459248,'663b19','16-bit original button count'),
(0x45925c,'660fb64f0c','requirement receives low byte of raw16bit argument'),
(0x459262,'ff5704','requirement invoked only on current row'),
(0x45926c,'8b4dfc4383c714','hidden requirement advances row cursor'),
(0x4592a6,'0fb70f0fbf56203bd1','unsigned authored row position compared with current dialog'),
(0x4592af,'0f8c87000000','dialog preceding visible row remains hidden without consuming row'),
(0x4592b8,'668b4702','icon consumed after position and requirement'),
(0x459336,'83c71443','visible row advances cursor'),
(0x4233bc,'c645ff1c','Reaver Stop emits native opcode28'),
(0x4233dc,'c645ff1b','Carrier Stop emits native opcode27'),
(0x4241b0,'c605921664003b','Reaver Attack unit order59'),
(0x4241b7,'c605911664000e','Reaver Attack ground order14'),
(0x424210,'c6059216640035','Carrier Attack unit order53'),
(0x424217,'c605911664000e','Carrier Attack ground order14'),
(0x424260,'b033a291166400a293166400','Carrier/Reaver Move ground order51'),
(0x42427c,'c6059216640031','Carrier/Reaver Move unit order49'),
(0x424320,'b008a292166400a291166400','Suicide Attack unit/ground order8'),
(0x423c41,'6a2e8bf1','Nydus exit placement order46 with authored type inECX'),
(0x428346,'8b91d0000000','HasNoExit reads unit+D0'),
(0x428364,'008b90dc000000','UniformBurrowStop reads native status bit4'),
(0x4286bb,'8a88c800000084c9','HasScarabs reads inside-count byte'),
(0x4286fb,'8a88c90000000288c8000000','HasInterceptors sums inside/outside bytes modulo256'),
(0x429727,'52bf20000000e8','LurkerMorph uses fixed tech32'),
# These witnesses identify the remaining gaps, not implemented compatibility.
(0x423e90,'a14872590056668b7064689b000000','PlaceCOP uses selected unit type and placement order155'),
(0x4ecd07,'1c','Order155 frame dispatch selects branch28'),
(0x4ecc4c,'29c64e00','Order155 dispatch branch28 is4EC629'),
(0x4ec629,'8bc6e88079ffff','Order155 dispatch calls4E3FB0'),
(0x4e401b,'e890fff8ff','COP order calls real building-placement validator'),
(0x4e4061,'668b4e5a668b46588bd6e880790000','COP relocation consumes native order-target coordinates'),
(0x4e40aa,'66c78694000000e400','Successful COP placement clears per-unit buttons to228'),
(0x4e4111,'bae4000000b399e8d304f9ff','COP placement queues CTFCOPInit153'),
(0x4e4213,'813df8d65800580200007277','CTFCOPInit waits until global frame600'),
(0x4e426b,'b9d7000000e85bc7fbff','CTFCOPInit creates actual Flag unit215'),
(0x4e428e,'b19ae87b10f9ff','CTFCOPInit changes to CTFCOPStarted154'),
(0x4deac0,'a1140f6d0085c07415','Replay play/pause requirement checks isReplay'),
(0x4deace,'3b058c2651007508','Replay play/pause requirement checks local controller'),
(0x4deb06,'833dd4df6c00067509833d58e0500010','Replay speed-up upper limit is index6 and multiplier16'),
(0x4deb18,'a1b0116d0085c07406','Replay speed-up requirement checks pause state'),
(0x4deb56,'8b0dd4df6c0085c9b8010000007508390558e05000','Replay slow-down requirement reads speed and multiplier'),
(0x4df2a1,'c645f456c645f5008945fa','Speed-up emits replay-control packet86 with pause false'),
(0x4df2d7,'85c00f94c0','Replay play/pause toggles pause state'),
(0x4df2ea,'c645f4568845f5','Play/pause emits replay-control packet86'),
(0x4df341,'c645f456c645f5008945fa','Slow-down emits replay-control packet86 with pause false'),
]
rows=[]
for at,h,note in witnesses:
 b=bytes.fromhex(h);actual=raw[at-0x400000:at-0x400000+len(b)];rows.append(dict(address=hex(at),expected=h,actual=actual.hex(),passed=b==actual,meaning=note))
a.output.parent.mkdir(parents=True,exist_ok=True);report=dict(build=98,referenceSha256=sha,passed=all(r['passed'] for r in rows),staticOnly=True,witnesses=rows);a.output.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2));raise SystemExit(not report['passed'])
