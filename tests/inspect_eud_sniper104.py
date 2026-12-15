#!/usr/bin/env python3
"""Identify Sniper Sanctuary's drop-window writes; never execute the reference PE."""
from pathlib import Path
import argparse, hashlib, json, struct
from inspect_eud_data99 import Image, EXE_SHA, need
from inspect_session97 import inspect as inspect_clock

CHK_SHA='2dd48950c4922e286d8b512211eaa84fe082554cf60e3c8b9071744ab7ba7658'
MAP_SHA='30307b4a60ca7854ee73e030af689f5b612455ad422d6917061d49ee21a1816f'
REF='https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/'
WITNESSES=[
 (0x4720d5,'ff15c4e04f00a37ccc5900a388cc590005402bfeff','Initialize tick samples, subtract 120000 milliseconds'),
 (0x4720fe,'a378cc5900','Initialize last-drop timestamp'),
 (0x4a2bf0,'ff15c4e04f00a37ccc5900a388cc590005402bfeff','Second initialization subtracts 120000 milliseconds'),
 (0x4a2c19,'a378cc5900','Second initialization stores last-drop timestamp'),
 (0x4a2b20,'ff15c4e04f008b0d78cc590081c1c0d401003bc17717a180cc590083f802721383e80283f82da380cc59007605b82d000000c333c0a380cc5900c3','Unsigned tick comparison; reset to 45 or subtract two from countdown, flooring at zero'),
 (0x4a3320,'ff15c4e04f008b0d78cc590081c1c0d401003bc17712a180cc590083f802722d83e80283f82d7605b82d000000ba50324a00b9d8405000a380cc5900','Drop-dialog opening computes and stores countdown with the same policy'),
 (0x4a336d,'33c0ebdc','Countdown below two becomes zero'),
 (0x4a34a2,'c605c25b6d0000ffd75fa378cc5900','Closing drop loop refreshes last-drop timestamp'),
]

def inspect(exe,chk,live=None):
 raw=exe.read_bytes();need(hashlib.sha256(raw).hexdigest()==EXE_SHA,'Reference executable changed')
 image=Image(raw);witnesses=[]
 for address,pattern,meaning in WITNESSES:
  need(image.bytes(address,len(bytes.fromhex(pattern)))==bytes.fromhex(pattern),'Changed PE witness '+hex(address))
  witnesses.append(dict(address=f'0x{address:08X}',bytes=pattern,meaning=meaning))
 source=chk.read_bytes();need(hashlib.sha256(source).hexdigest()==CHK_SHA,'Original Sniper CHK changed')
 at=0;triggers=[]
 while at+8<=len(source):
  tag,size=struct.unpack_from('<4sI',source,at);at+=8
  need(at+size<=len(source),'Truncated original CHK')
  if tag==b'TRIG':triggers.append(source[at:at+size])
  at+=size
 need(len(triggers)==1,'Expected one original TRIG section')
 node=triggers[0][238*2400:239*2400]
 expected=bytes.fromhex('00000000000000000000000000000000454a00000000f0ff00002d0714000000'
                        '00000000000000000000000000000000474a00000200000000002d0714000000')
 need(node[320:384]==expected,'Original authored writes changed')
 actions=[]
 for index in range(2):
  fields=struct.unpack_from('<6IH4BH',node,320+32*index)
  address=(0x58a364+4*fields[4]+48*fields[6])&0xffffffff
  need(fields[7:9]==(45,7),'Expected SetDeaths/SetTo')
  actions.append(dict(address=f'0x{address:08X}',value=f'0x{fields[5]:08X}',modifier='SetTo',masked=False))
 live_hash=None
 if live:
  payload=live.read_bytes();offset=0x104584a0-0x10000000
  need(payload[offset+328:offset+392]==expected,'Observed live trigger differs from original map')
  live_hash=hashlib.sha256(payload).hexdigest()
 sources={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in
  (Path(__file__),Path(__file__).with_name('inspect_eud_data99.py'),Path(__file__).with_name('inspect_session97.py'))}
 return dict(testedBuild=104,passed=True,executed=False,executableSha256=EXE_SHA,sourceSha256=sources,
  clockImport=inspect_clock(exe)['clockImport'],instructionWitnesses=witnesses,
  originalMapSha256=MAP_SHA,originalChkSha256=CHK_SHA,originalTriggerIndex=238,
  observedTrigger='0x104584A0',observedFrame=10,authoredActions=actions,liveTriggersSha256=live_hash,
  primaryReferences=[REF+'LastTimeforDropWindow.md',REF+'DropTimer.md'],
  support='Remains unsupported: the native provider has no retail drop-window/player-removal consumer. No spare storage or map exception was added.',
  limit='Static identification and exact original/live action comparison, not a playable-map pass.')

if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True)
 p.add_argument('--chk',type=Path,required=True);p.add_argument('--live-triggers',type=Path)
 p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 report=inspect(a.exe,a.chk,a.live_triggers);a.output.parent.mkdir(parents=True,exist_ok=True)
 a.output.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:report[k] for k in ('passed','executed','authoredActions','support')}))
