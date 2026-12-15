#!/usr/bin/env python3
"""Verify classic hit fixes and the undeclared resident-pointer boundary."""
from pathlib import Path
import argparse,json,struct
from inspect_eud_data99 import Image,EXE_SHA,need,sha
from inspect_image_reference105 import WITNESSES as PREPARATION105

ASSET_SHA='b9338a69d7eec5eb7469f2cca137dff2ed023ca1a85e2aa88ca761161f409f89'
WITNESSES=PREPARATION105+[
 (0x4d4dd0,'8a014184c00fb6d0790a','Hit testing consumes its first opcode even at x=0'),
 (0x4d4de4,'a840740883e2bf2bf241eb04','Repeat hit run consumes one color byte'),
 (0x4d4df0,'2bf203ca85f67fd8','Literal hit run advances by its payload; continue only while x>0'),
 (0x4d4df8,'c1e807f7d083e001','Hit result is opaque for literal/repeat and false for transparent'),
 (0x4d570f,'0fb6380fb77602d1e72bf72bf28bd6','Mirror hit coordinate remains GRP width minus twice frame offset minus x'),
 (0x47aefc,'668b11','GRP loader reads the declared frame count'),
 (0x47aeff,'81e2ff7f0000','GRP loader masks declared count to fifteen bits'),
 (0x47af07,'8d44d10a','GRP loader starts at the final declared frame data-word slot'),
 (0x47af10,'8b78f883e80881e7ffffff7f03f94a893875ed','Exactly declared-count words are masked, rebased by GRP address and stored'),
 (0x4d4dc7,'8b40040fb70c4803c8','Hit consumer dereferences the resident data word directly; no GRP-base addition'),
]

def source_hashes():
 here=Path(__file__).resolve().parent
 return {'tests/'+n:sha((here/n).read_bytes()) for n in
  ('inspect_graphics_reference108.py','inspect_image_reference105.py','inspect_eud_data99.py')}

def inspect(reference,asset):
 raw=reference.read_bytes();grp=asset.read_bytes()
 need(sha(raw)==EXE_SHA,'Wrong pinned retail executable')
 need(sha(grp)==ASSET_SHA,'Wrong pinned NukeHit GRP')
 image=Image(raw);pins=[]
 for address,expected,meaning in WITNESSES:
  actual=image.bytes(address,len(bytes.fromhex(expected))).hex()
  need(actual==expected,'Instruction witness differs at '+hex(address))
  pins.append(dict(address=hex(address),bytes=actual,meaning=meaning))
 declared,gw,gh=struct.unpack_from('<3H',grp);index=1792;header=6+index*8
 need(len(grp)==290200 and declared==26 and header+8<=len(grp),'Imported source geometry differs')
 x,y,w,h,table=struct.unpack_from('<4BI',grp,header)
 need((x,y,w,h,table)==(98,63,207,218,126209),'Pinned nonempty frame header differs')
 # Reproduce the documented fixup algebra with an illustrative base; this is
 # not an observation of any actual allocation address or resident memory.
 illustrative_base=0x40000000;resident=bytearray(grp)
 for frame in range(declared&0x7fff):
  slot=6+8*frame+4;word=struct.unpack_from('<I',resident,slot)[0]
  struct.pack_into('<I',resident,slot,((word&0x7fffffff)+illustrative_base)&0xffffffff)
 before=struct.unpack_from('<I',grp,10)[0];after=struct.unpack_from('<I',resident,10)[0]
 unchanged=struct.unpack_from('<I',resident,header+4)[0]
 need(after==before+illustrative_base,'Declared pointer did not receive loader relocation')
 need(unchanged==table,'Undeclared word unexpectedly received declared-table relocation')
 return dict(referenceSha256=EXE_SHA,assetSha256=ASSET_SHA,assetName='unit/thingy\\NukeHit.grp',imageId=318,
  assetBytes=len(grp),declaredFrames=declared,grpWidth=gw,grpHeight=gh,requestedFrame=index,
  headerOffset=header,headerBytes=grp[header:header+8].hex(),offsetX=x,offsetY=y,width=w,height=h,
  rawUndeclaredDataWord=table,illustrativeRelocationBase=illustrative_base,
  declaredFrame0DataWordBefore=before,declaredFrame0DataWordAfter=after,
  undeclaredDataWordAfterDeclaredRelocation=unchanged,
  headerEntirelySourceBacked=True,pixelDataSourceRelativeInterpretationJustified=False,
  admission='rejected-unproven-resident-pointer',actualAllocationAddressKnown=False,witnesses=pins)

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--reference',type=Path,required=True);p.add_argument('--asset',type=Path,required=True)
 p.add_argument('--report',type=Path,required=True);a=p.parse_args();before=source_hashes()
 inputs={str(f.resolve()):sha(f.read_bytes()) for f in (a.reference,a.asset)}
 report=dict(build=108,testedBuild=108,passed=False,staticOnly=True,referenceExecutableRun=False,
  sourceSha256=before,inputSha256=inputs,
  conclusion='Classic hit testing consumes its first opcode and skips literal payloads before the x<=0 endpoint test. The loader relocates only declared frame data words. An undeclared nonempty header does not therefore justify interpreting its original word as a source-relative pixel offset.',
  limits=['The supplied asset provides a negative pointer-classification witness, not an admitted nonempty frame or map pass.',
   'The illustrative relocation base is algebraic only; no actual allocation address or accessible resident pixel range is asserted.',
   'Zero-height105 remains separately justified by consumers exiting before pixel-pointer dereference.',
   'Static inspection is not retail execution. External resident memory, GRP mutation, LO/iscript and modern layouts remain separate.'])
 try:
  report.update(inspect(a.reference,a.asset));report['sourcesUnchangedDuringRun']=before==source_hashes()
  report['originalInputsUnchangedDuringRun']=all(sha(Path(f).read_bytes())==h for f,h in inputs.items())
  need(report['sourcesUnchangedDuringRun'] and report['originalInputsUnchangedDuringRun'],'Source/input changed during inspection')
  report['passed']=True
 except (ValueError,IndexError,struct.error) as ex:report['error']=str(ex)
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps(dict(passed=report['passed'],witnesses=len(report.get('witnesses',[])),admission=report.get('admission'),error=report.get('error'))))
 return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
