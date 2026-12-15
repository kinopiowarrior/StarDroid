#!/usr/bin/env python3
"""Reproduce the bounded DAT layout and resident-GRP loader evidence; no retail code execution."""
from pathlib import Path
import argparse,datetime,json,struct
from inspect_eud_data99 import Image,EXE_SHA,need,sha
from inspect_graphics_reference108 import WITNESSES

def inspect(path):
 raw=path.read_bytes();need(sha(raw)==EXE_SHA,'Wrong pinned retail executable');image=Image(raw);pins=[]
 for address,expected,meaning in WITNESSES:
  if not 0x47aefc<=address<=0x47af21:continue
  actual=image.bytes(address,len(bytes.fromhex(expected))).hex();need(actual==expected,'GRP relocation witness differs');pins.append(dict(address=hex(address),bytes=actual,meaning=meaning))
 descriptors=[];columns=[]
 for i in range(54):
  at=0x513c30+i*12;base,width,count=struct.unpack('<III',image.bytes(at,12));columns.append((base,width,count))
  if base in(0x664980,0x661440,0x661518):descriptors.append(dict(index=i,address=hex(at),base=hex(base),width=width,count=count,end=hex(base+width*count)))
 need(len(descriptors)==3,'Missing DAT descriptors');infest=next(x for x in descriptors if x['base']=='0x664980');need((infest['width'],infest['count'])==(2,96),'Infestation layout differs')
 padding=[]
 for (base,width,count),(following,_,_)in zip(sorted(columns),sorted(columns)[1:]):
  end=base+width*count
  if end==following:continue
  need(following-end==4 and image.bytes(end,4)==bytes(4),'DAT gap differs from four zero bytes');padding.append(hex(end))
 need(len(padding)==33,'DAT padding count differs')
 return dict(referenceSha256=EXE_SHA,passed=True,staticEvidenceOnly=True,datDescriptors=descriptors,zeroPadding=dict(addresses=padding,bytesPerSlot=4,totalBytes=132,initialValue=0),residentGrpLoader=pins,limitations=['Static original descriptors establish exact four-byte alignment slots; no adjacent bytes are admitted.','Virtual GRP allocations are deterministic owned addresses, not observations of retail heap addresses.','General GRP pixel-byte edits and arbitrary foreign/interior pointer targets remain unsupported; exact owned GRP aliases are supported.'])
def source_hashes():
 here=Path(__file__).resolve().parent
 return {'tests/'+name:sha((here/name).read_bytes()) for name in
         ('inspect_common_reference109.py','inspect_eud_data99.py',
          'inspect_graphics_reference108.py','inspect_image_reference105.py')}
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--reference',type=Path,required=True)
 p.add_argument('--report',type=Path,required=True)
 a=p.parse_args();reference=a.reference.resolve()
 sources=source_hashes();inputs={str(reference):sha(reference.read_bytes())}
 report=inspect(reference)
 source_stable=sources==source_hashes()
 input_stable=inputs[str(reference)]==sha(reference.read_bytes())
 report.update(build=109,engineValidation=False,
     createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
     sourceSha256=sources,inputSha256=inputs,
     sourcesUnchangedDuringRun=source_stable,
     originalInputsUnchangedDuringRun=input_stable,
     passed=report['passed'] and source_stable and input_stable)
 a.report.parent.mkdir(parents=True,exist_ok=True)
 a.report.write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps(report,indent=2))
 return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
