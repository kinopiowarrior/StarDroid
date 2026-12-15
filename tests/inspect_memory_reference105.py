#!/usr/bin/env python3
"""Static primary-source witnesses for recipient modes and bounded CUnit fields."""
from pathlib import Path
import argparse,hashlib,json
from inspect_eud_data99 import Image
EXE_SHA='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
UNIT_SHA='66910b469b1837d24ae0cc3ee7a4a449ff5495459da89b7148007f28572fb2d6'
WITNESSES=[
(0x4f3283,'0fb60544c16800','Send reads editor mode byte'),
(0x4f328a,'83e802','Mode2 dispatch'),
(0x4f328e,'668b3ddaf15700','Save selected recipient filter'),
(0x4f3297,'48751d','Mode3 dispatch; mode4 keeps selected filter'),
(0x4f329a,'e811cbf9ff','Mode3 calls alliance mask builder48FDB0'),
(0x4f32ae,'66c705daf15700ffff','Mode2 temporarily uses all-recipient mask'),
(0x4f32b7,'e864f1fcff','Selected mask reaches real sender4C2420'),
(0x4f32bc,'66893ddaf15700','Restore previously selected recipient filter'),
(0x48fdcd,'a184265100','Alliance builder reads local player'),
(0x48fdd3,'8d3c408d3cbd34d65800','Alliance row is player times12 at58D634'),
(0x48fde2,'803f007408','Nonzero sender alliance row selects recipient'),
(0x4c2480,'0fb705daf15700','Sender reads recipient mask'),
(0x4c2487,'ba010000008bcbd3e285d0','Sender tests one recipient bit'),
(0x4c2494,'80fb087342','Sender limits recipient IDs below8'),
(0x4a033c,'33c9','InitializeUnitBase clears ECX'),
(0x4a0357,'8d5674','Initialization substructure starts at CUnit74'),
(0x4a036b,'894a18','Clears CUnit8C through8F on allocation'),
(0x453452,'0fb6864f010000','Repulse pressure reads stored Y byte14F'),
(0x453459,'0fb68e4e010000','Repulse pressure reads stored X byte14E'),
(0x453460,'69c0ab000000','Stored cell indexes native171-wide grid'),
(0x453466,'0305d85c6d00','Pressure resolves native grid base'),
(0x45346c,'8a04013c01','Stored cell pressure controls motion'),
(0x45fbe8,'83c0ef','Force group dispatcher subtracts17'),
(0x45fc0a,'8d0cc0','Player record address begins player times9'),
(0x45fc0d,'8a0c8deaee5700','Force condition/action callback reads live byte57EEEA plus36 timesplayer'),
(0x45fc17,'3b55f8','Compare live force against requested force'),
(0x45fc25,'ffd3','Apply group callback only to matching player'),
]
def sha(data):return hashlib.sha256(data).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--unit-header',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args()
 raw=a.reference.read_bytes();assert sha(raw)==EXE_SHA,'Pinned retail executable changed';image=Image(raw);rows=[]
 for address,hexbytes,meaning in WITNESSES:
  actual=image.bytes(address,len(hexbytes)//2).hex();assert actual==hexbytes,(hex(address),actual,hexbytes)
  rows.append(dict(address=hex(address),bytes=actual,meaning=meaning))
 source=a.unit_header.read_bytes();assert sha(source)==UNIT_SHA,'Pinned teippi unit header changed';assert b'uint16_t unused8c;'in source
 references=[]
 for filename,expected,needles in [
  ('teippi-player.h','d8747d703d542e76e5bce62505dd24a378fbac808d00ccc4a152ecc78ec0750d',['uint8_t team;','char name[0x19];']),
  ('teippi-unit_build.cpp','8895b96a1134b5ae89f4b0180d91735e63834056793fd328e496499c06f27f1a',['int train_unit_id = build_queue[current_build_slot];','IssueSecondaryOrder(OrderId::Nothing);']),
  ('teippi-triggers.cpp','30e1145b8da1f0233b13b43db99f2b866b5f866f54730ad6932e96c3184c5115',['TriggerList *triggers = &bw::triggers[player];','bw::ProgressTriggerList(triggers);'])]:
  body=(a.unit_header.parent/filename).read_bytes();assert sha(body)==expected,filename
  assert all(needle.encode()in body for needle in needles),filename
  references.append(dict(url='https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/'+filename.removeprefix('teippi-'),sha256=expected))
 report=dict(build=105,passed=True,sourceSha256={'tests/inspect_memory_reference105.py':sha(Path(__file__).read_bytes())},staticOnly=True,peExecuted=False,retailSha256=EXE_SHA,instructionWitnesses=rows,additionalPrimaryReferences=references,
  primarySource=dict(url='https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unit.h',sha256=UNIT_SHA,declaration='uint16_t unused8c;'),
  limits=['Witnesses identify byte layout and consumers; runtime/Java tests are separate.','No retail executable, assets or implementation source are redistributed.','Direct retail recipient-filter memory is not part of this portable interface.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=True,retailWitnesses=len(rows),pinnedPrimaryFiles=4)))
if __name__=='__main__':main()
