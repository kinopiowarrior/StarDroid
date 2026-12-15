#!/usr/bin/env python3
"""Static1.16.1 witnesses for raw unit status and detection cleanup."""
from pathlib import Path
import argparse,hashlib,json
from inspect_eud_data99 import Image,EXE_SHA
from inspect_unit_lifecycle101 import WITNESSES as LIFECYCLE

WITNESSES=[
 (0x4eb4da,'a801','Native energy update checks raw Completed bit'),
 (0x4eb4e2,'f6c403','Native energy update checks both invisibility status bits'),
 (0x4eb4e7,'f6c408','Native energy update checks raw free-invisibility bit separately'),
 (0x4eb55c,'8d79086689bea2000000','Normal energy regeneration adds8 raw units and stores energy WORD'),
 (0x46f172,'8bbedc000000f7c700030000','Unit selection/visibility reads raw status and masks invisibility bits'),
 (0x46f180,'8586e4000000','Visibility tests separate detected-player flags'),
 (0x443393,'e898ddffff','Detection refresh computes new native detection flags'),
 (0x4433a2,'81f900000080','Detection refresh recognizes80000000 sentinel'),
 (0x4433ae,'81e1ff000000','Sentinel lost-detection set uses eight human-player bits'),
 (0x4433c3,'8986e4000000','Detection refresh stores newly calculated full DWORD'),
 (0x4433c9,'f7d023c7740656e8cbb40500','Lost-detection flags call49E8A0 before local presentation refresh'),
 (0x49e8a7,'81e3ff0f0000','Target cleanup masks player bits to12 entries before indexing lists'),
 (0x49e8c8,'8b348df8836200','Target cleanup loads first unit from the actual12-player list table'),
 (0x49e8eb,'8b766c','Target cleanup follows player-unit next link'),
 (0x4f1980,'f780dc00000000001000','Native movement/collision path tests raw ground-collision status'),
 (0x49afe0,'558bec8b90dc00000033c98a6d0833ca81e10003000033d18990dc0000005dc20400','Complete direct invisibility-bit setter stores status without cloak/census helper calls'),
]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
 p.add_argument('--references-dir',type=Path,required=True);a=p.parse_args();assert sha(a.reference)==EXE_SHA
 image=Image(a.reference.read_bytes());rows=[]
 for address,expected,meaning in [*LIFECYCLE,*WITNESSES]:
  actual=image.bytes(address,len(bytes.fromhex(expected))).hex();assert actual==expected,(hex(address),actual,expected)
  rows.append({'address':hex(address),'bytes':actual,'meaning':meaning})
 manifest=Path(__file__).with_name('eud_units102_references.json');refs=json.loads(manifest.read_text())['references'];inputs={str(a.reference.resolve()):EXE_SHA}
 for row in refs:
  f=a.references_dir/row['file'];raw=f.read_bytes();assert sha(f)==row['sha256'];assert hashlib.sha1(('blob '+str(len(raw))+'\0').encode()+raw).hexdigest()==row['gitBlobSha1'];inputs[str(f.resolve())]=row['sha256']
 dependencies=[Path(__file__),Path(__file__).with_name('inspect_eud_data99.py'),Path(__file__).with_name('inspect_unit_lifecycle101.py'),manifest]
 result=dict(build=102,passed=True,staticOnly=True,referenceExecutableRun=False,referenceSha256=EXE_SHA,
  witnesses=rows,inputSha256=inputs,sourceSha256={str(f.resolve()):sha(f) for f in dependencies},githubReferences=refs,
  limits=['No original executable was run. These are field/consumer witnesses, not full-game equivalence.',
   'Raw status writes do not imply higher-level cloak/completion commands. Unsupported cargo/building/air/burrow/animation changes remain rejected.'])
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({'passed':True,'witnesses':len(rows)}))
if __name__=='__main__':main()
