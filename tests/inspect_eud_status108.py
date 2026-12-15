#!/usr/bin/env python3
"""Check exact primary classic CUnit timer layout and consumer witnesses as data."""
from pathlib import Path
import argparse,datetime,hashlib,json
from inspect_eud_data99 import Image
EXE_SHA='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
UNIT_SHA='66910b469b1837d24ae0cc3ee7a4a449ff5495459da89b7148007f28572fb2d6'
FIELDS=[(0x114,'matrix_timer'),(0x115,'stim_timer'),(0x116,'ensnare_timer'),(0x117,'lockdown_timer'),(0x118,'irradiate_timer'),(0x119,'stasis_timer'),(0x11a,'plague_timer'),(0x11b,'is_under_storm'),(0x124,'mael_timer')]
WITNESSES=[
 (0x492f74,'8a8619010000','Stasis byte read'),(0x492f83,'888619010000','Stasis decremented byte stored'),(0x492f89,'7505e840330600','Only expiry calls stasis cleanup'),
 (0x492f90,'8a8615010000','Stim byte read'),(0x492f9c,'888615010000','Stim decremented byte stored'),(0x492fa2,'75078bc6e86513fcff','Stim expiry refreshes speed'),
 (0x492fab,'8a8616010000','Ensnare byte read'),(0x492fb7,'888616010000','Ensnare decremented byte stored'),
 (0x492fdd,'8a8614010000','Defensive matrix byte read'),(0x492fe9,'888614010000','Defensive matrix decremented byte stored'),(0x492ff1,'0fb78e12010000','Matrix expiry consumes remaining absorption WORD'),
 (0x492fff,'8a8618010000','Irradiate byte read'),(0x49300d,'888618010000e8a825fcff','Irradiate stores decremented timer then deals damage, including final tick'),
 (0x493037,'899e1c010000c6862001000008','Irradiate expiry clears source and resets owner8'),
 (0x493044,'8a8617010000','Lockdown byte read'),(0x493050,'888617010000','Lockdown decremented byte stored'),
 (0x49305d,'8a8624010000','Maelstrom byte read'),(0x493069,'888624010000','Maelstrom decremented byte stored'),
 (0x493076,'8a861a010000','Plague byte read'),(0x493082,'88861a010000','Plague decremented byte stored'),(0x4930b2,'3bc87e0c','Plague only damages above its damage threshold'),
 (0x4930e1,'8a861b010000','Storm suppression byte read'),(0x4930ed,'88861b010000','Storm suppression decremented byte stored'),
 (0x4ec335,'8a8e22010000fec1','Unit update increments master spell phase'),(0x4ec33f,'3c08','Status tick threshold is eight frames'),(0x4ec34b,'c6862201000000e8196cfaff','Eighth phase resets and invokes timer consumer'),
 (0x48b5de,'8a861b010000','Storm splash reads suppression byte'),(0x48b5ec,'c6861b01000001','A storm hit stores suppression1'),
 (0x475de9,'8a9615010000','Speed consumer reads stim'),(0x475e07,'8a9616010000','Speed consumer reads ensnare'),
 (0x4f61b4,'389f17010000','Disable cleanup checks remaining lockdown'),(0x4f61bc,'389f19010000','Disable cleanup checks remaining stasis'),(0x4f61c4,'389f24010000','Disable cleanup checks remaining maelstrom')]
def sha(data):return hashlib.sha256(data).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--unit-header',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args()
 raw=a.reference.read_bytes();assert sha(raw)==EXE_SHA,'Pinned retail executable changed';image=Image(raw);rows=[]
 for address,expected,meaning in WITNESSES:
  actual=image.bytes(address,len(expected)//2).hex();assert actual==expected,(hex(address),actual,expected);rows.append(dict(address=hex(address),bytes=actual,meaning=meaning))
 header=a.unit_header.read_bytes();assert sha(header)==UNIT_SHA,'Pinned Teippi header changed'
 for _,field in FIELDS:assert ('uint8_t '+field+';').encode() in header,field
 root=Path(__file__).resolve().parents[1]
 report=dict(build=108,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=True,staticOnly=True,peExecuted=False,
  sourceSha256={str(path.relative_to(root)):sha(path.read_bytes()) for path in [Path(__file__).resolve(),root/'tests/inspect_eud_data99.py']},
  inputSha256={str(a.reference.resolve()):sha(raw),str(a.unit_header.resolve()):sha(header)},retailSha256=EXE_SHA,instructionWitnesses=rows,
  primarySource=dict(url='https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unit.h',sha256=UNIT_SHA,fields=[dict(offset=hex(offset),declaration='uint8_t '+field+';')for offset,field in FIELDS]),
  limits=['Static layout/consumer evidence; native runtime tests are separate.','Retail executable is inspected as data and never executed or redistributed.','Raw timer writes do not synthesize the effects of a spell cast.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=True,retailWitnesses=len(rows),timerBytes=len(FIELDS))))
if __name__=='__main__':main()
