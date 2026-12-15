#!/usr/bin/env python3
"""Statically verify the two supported retail orders.dat byte columns."""
from pathlib import Path
import argparse,hashlib,json,re,subprocess
from inspect_eud_data99 import Image
ROOT=Path(__file__).resolve().parents[1]
EXE_SHA='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
WITNESSES=[
 (0x513ed4,'004b660001000000bd000000','UseWeaponTargetting DAT descriptor: base,width1,count189'),
 (0x513f28,'0057660001000000bd000000','CanBeQueued DAT descriptor: base,width1,count189'),
 (0x476d3b,'8a91004b660084d2742c','Ownership transfer tests own raw targeting byte for zero'),
 (0x476da4,'8a99004b660084db7430','Ownership transfer tests visible attacker targeting byte for zero'),
 (0x476e14,'8a99004b660084db7430','Ownership transfer tests hidden attacker targeting byte for zero'),
 (0x4c04eb,'8a9a004b660084db743d','Alliance change tests raw targeting byte for zero'),
 (0x492254,'8a83004b660084c0741e','Spell validity selects weapon check for any nonzero targeting byte'),
 (0x475505,'80bf00576600000f84c0000000','Issue-order queue gate compares raw queue byte with zero'),
]
def sha(raw):return hashlib.sha256(raw).hexdigest()
def need(value,why):
 if not value:raise RuntimeError(why)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--targeting-reference',type=Path,required=True);p.add_argument('--queue-reference',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 raw=a.reference.read_bytes();need(sha(raw)==EXE_SHA,'Pinned executable differs');image=Image(raw);witnesses=[];inputs={str(a.reference.resolve()):sha(raw)}
 for address,expected,meaning in WITNESSES:
  actual=image.bytes(address,len(bytes.fromhex(expected))).hex();need(actual==expected,'Pinned static witness differs at'+hex(address));witnesses.append(dict(address=hex(address),bytes=actual,meaning=meaning))
 columns=[]
 for base,name,path in [(0x664b00,'UseWeaponTargetting',a.targeting_reference),(0x665700,'CanBeQueued',a.queue_reference)]:
  reference=path.read_bytes();inputs[str(path.resolve())]=sha(reference);text=reference.decode();need(f'{base:X}'in text and re.search(r'Length\s*\|\s*189',text)and re.search(r'Size\s*\|\s*1',text),'Primary reference table differs')
  section=image.section(base,192);need(base+189>=section['start']+section['rawSize']and image.bytes(base+189,3)==bytes(3),'Aligned tail is not initial zero-fill')
  columns.append(dict(name=name,base=hex(base),entries=189,width=1,primaryUrl='https://github.com/armoha/eud-book/blob/master/src/offsets/Orders.dat-'+name+'.md',primarySha256=sha(reference),readonlyPadding=dict(base=hex(base+189),bytes=3,initialZeroFill=True)))
 disasm=subprocess.run(['objdump','-d','-M','intel',str(a.reference)],check=True,stdout=subprocess.PIPE,text=True).stdout
 direct_padding=[]
 for line in disasm.splitlines():
  parts=line.split('\t')
  if len(parts)<3:continue
  values=[int(v,16)for v in re.findall(r'0x([0-9a-f]+)',' '.join(parts[2:]))]
  if any(0x664bbd<=v<0x664bc0 or 0x6657bd<=v<0x6657c0 for v in values):direct_padding.append(line.strip())
 need(not direct_padding,'New direct padding reference needs review')
 sources=[Path(__file__),ROOT/'tests/inspect_eud_data99.py',ROOT/'native-engine/data_types.h',ROOT/'native-engine/data_loading.h',ROOT/'native-engine/bwgame.h',ROOT/'native-engine/actions.h',ROOT/'native-engine/web/campaign_ai.h',ROOT/'native-engine/eud_memory95.h',ROOT/'native-engine/web/eud_restore95.h',ROOT/'native/save_state.h']
 report=dict(build=101,passed=True,staticOnly=True,peExecuted=False,columns=columns,instructionWitnesses=witnesses,directPaddingReferences=direct_padding,inputSha256=inputs,sourceSha256={str(path.relative_to(ROOT)):sha(path.read_bytes())for path in sources},limits=['Only two raw orders.dat columns are covered, not all orders.dat behavior.','Padding is outside the two189-entry loader ranges and initial zero-filled; writes to padding remain unsupported.','A direct-operand scan does not prove absence of every computed indirect access.','The native AI selection consumer is tested in the runtime suite; these retail witnesses do not claim identical AI policy.','No reference PE or complete original map is executed by this proof.'])
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=True,columns=2,staticWitnesses=len(witnesses))))
if __name__=='__main__':main()
