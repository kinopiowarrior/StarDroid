#!/usr/bin/env python3
"""Static retail camera-origin consumer witnesses; portable cadence is separate."""
from pathlib import Path
import argparse,json
from inspect_eud_data99 import Image,EXE_SHA,need,sha
WITNESSES=[
 (0x49bfd0,'8b0d8c846200','Parallax update reads current X'),
 (0x49bfd6,'a1a8846200','Parallax update reads current Y'),
 (0x49bfdc,'8b1d70846200','Parallax update reads retained Y'),
 (0x49bfe4,'8b3d48846200','Parallax update reads retained X'),
 (0x49bfea,'2bf92bd8','Compute retained-minus-current origin deltas'),
 (0x49c030,'a18c846200','Read current X after updating parallax state'),
 (0x49c035,'8b0da8846200','Read current Y after updating parallax state'),
 (0x49c03b,'a348846200','Copy current X to retained X'),
 (0x49c04d,'890d70846200','Copy current Y to retained Y'),
 (0x49c0d1,'a38c846200','Ordinary scrolling writes current X'),
 (0x49c106,'a348846200','Ordinary scrolling also updates retained X'),
 (0x4d582b,'8b158c846200','Image preparation reads current X'),
 (0x4d5837,'8b35a8846200','Image preparation reads current Y'),
]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args()
 raw=a.reference.read_bytes();need(sha(raw)==EXE_SHA,'Wrong retail reference');image=Image(raw);rows=[]
 for address,expected,meaning in WITNESSES:
  actual=image.bytes(address,len(expected)//2).hex();need(actual==expected,'Camera witness differs at '+hex(address));rows.append(dict(address=hex(address),bytes=actual,meaning=meaning))
 source={str('tests/'+name):sha(Path(__file__).with_name(name).read_bytes())for name in ['inspect_camera_reference105.py','inspect_eud_data99.py']}
 report=dict(build=105,passed=True,staticOnly=True,retailExecuted=False,sourceSha256=source,inputSha256={str(a.reference.resolve()):EXE_SHA},instructionWitnesses=rows,
  limits=['Retail distinguishes current rendering origins from retained/parallax origins.','The native deterministic owner-pass commit is a documented portable policy, not a measured retail render cadence.','Runtime control/save/replay/render checks are a separate report.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=True,witnesses=len(rows))))
if __name__=='__main__':main()
