#!/usr/bin/env python3
"""Inspect pinned classic flag consumer instructions as data; never execute PE."""
from pathlib import Path
import argparse,datetime,hashlib,json
from inspect_eud_data99 import Image
EXE_SHA='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
WITNESSES=[
 (0x4f61a9,'8b87dc000000f6c404','Read CUnit status DWORD and test0x400 before disable timer checks'),
 (0x4f61b4,'389f17010000','Lockdown check follows status0x400'),
 (0x4f61bc,'389f19010000','Stasis check follows status0x400'),
 (0x4f61c4,'389f24010000','Maelstrom check follows status0x400'),
 (0x475dfa,'f786dc00000000000020','Weapon cooldown consumes status0x20000000'),
 (0x475e21,'d1e8','Positive cooldown modifier halves cooldown'),
 (0x47b602,'f782dc00000000000010','Movement modifier consumes status0x10000000'),
 (0x47b672,'f782dc00000000000010','Second movement modifier consumes status0x10000000'),
 (0x492f90,'8a8615010000','Ordinary status update reads stim timer'),
 (0x492f9c,'888615010000','Ordinary status update writes decremented stim timer'),
 (0x492fa2,'75078bc6e86513fcff','Only stim expiry calls native speed refresh')]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args();assert sha(a.reference)==EXE_SHA,'Pinned reference executable differs';im=Image(a.reference.read_bytes());rows=[]
 for addr,expected,meaning in WITNESSES:
  actual=im.bytes(addr,len(expected)//2).hex();assert actual==expected,(hex(addr),actual,expected);rows.append(dict(address=hex(addr),bytes=actual,meaning=meaning))
 root=Path(__file__).resolve().parents[1];out=dict(build=110,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=True,staticOnly=True,peExecuted=False,
  sourceSha256={str(p.relative_to(root)):sha(p) for p in [Path(__file__).resolve(),root/'tests/inspect_eud_data99.py',root/'tests/eud_flags110_reference.json']},
  inputSha256={str(a.reference.resolve()):EXE_SHA},instructionWitnesses=rows,limits=['Static consumer evidence; runtime behavior is checked separately.','Upstream eudplib0x8 Disabled label is not substituted for the verified0x400 native predicate.','Executable is never executed or distributed.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(out,indent=2)+'\n');print(json.dumps(dict(passed=True,witnesses=len(rows))))
if __name__=='__main__':main()
