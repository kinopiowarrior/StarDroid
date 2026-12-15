#!/usr/bin/env python3
"""Static-only retail chat-mode and exact original-map instruction witnesses."""
from pathlib import Path
import argparse,hashlib,json,struct
from inspect_eud_data99 import Image
EXE_SHA='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
CHK_SHA='0c32453bb8ffc0ed36ce98769fc6df0dd4d953aa4574fa1dfb985d6256106441'
WITNESSES=[
 (0x4f3283,'0fb60544c16800','Send reads a byte mode'),
 (0x4f32d9,'a044c1680084c0','Open/close branches on zero'),
 (0x4f3416,'c60544c1680000','Closing editor writes0'),
 (0x4f347f,'c60544c1680001','Offline opening writes1'),
 (0x4f3495,'c60544c1680002','All-recipient opening writes2'),
 (0x4f34ac,'881d44c16800','Allied mode writesBL, earlier loaded3'),
 (0x4f34dc,'c60544c1680004','Existing recipient filter mode writes4'),
 (0x4f35e9,'c60544c1680000','Editor initialization writes0'),
 (0x4f370d,'a044c1680084c0','Escape first checks editor open'),
 (0x4f32ae,'66c705daf15700ffff','Mode2 temporarily selects all recipients'),
 (0x4f3460,'a0b4f0570084c0','Opening checks recorded multiplayer byte'),
]
def sha(b):return hashlib.sha256(b).hexdigest()
def need(test,why):
 if not test:raise RuntimeError(why)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--map-chk',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
 raw=a.reference.read_bytes();need(sha(raw)==EXE_SHA,'Pinned executable changed');image=Image(raw);witness=[]
 for address,expected,meaning in WITNESSES:
  actual=image.bytes(address,len(bytes.fromhex(expected))).hex();need(actual==expected,'Instruction differs at'+hex(address));witness.append(dict(address=hex(address),bytes=actual,meaning=meaning))
 need(image.bytes(0x68c144,4)==bytes(4),'Initial editor/padding differs')
 chk=a.map_chk.read_bytes();need(sha(chk)==CHK_SHA,'Original map CHK changed');at=0;matches=[];writes=[];strings=None
 while at+8<=len(chk):
  tag,n=struct.unpack_from('<4sI',chk,at);at+=8;body=chk[at:at+n];at+=n
  if tag==b'STRx':strings=body
  if tag not in (b'STRx',b'TRIG'):continue
  for typ,size,delta in [(15,20,15),(45,32,26)]:
   start=0
   while True:
    pos=body.find(bytes([typ]),start);start=pos+1
    if pos<0:break
    off=pos-delta
    if off<0 or off+size>len(body):continue
    fields=struct.unpack_from('<IIIHBBBBH'if typ==15 else'<IIIIIIHBBBBH',body,off)
    address=(0x58a364+4*fields[1 if typ==15 else 4]+48*fields[3 if typ==15 else 6])&0xffffffff
    if address==0x68c144:
     (matches if typ==15 else writes).append(dict(section=tag.decode(),offset=hex(off),fields=fields))
 need([m['offset']for m in matches]==['0x141698','0x1b8698']and not writes,'Original direct chat access differs')
 need(all(m['fields']==(0,264056,0,0,10,15,0,0,0)for m in matches),'Original condition is not unmasked Exactly0')
 gates=[]
 for offset,mask in [(0x78cac,0x100),(0x1216d0,0x10000)]:
  c=struct.unpack_from('<IIIHBBBBH',strings,offset+8);need(c==(mask,12728,mask,0,10,15,0,0,0x4353),'Original keyboard gate differs');gates.append(dict(nodeOffset=hex(offset),word='0x596a44',mask=hex(mask)))
 need('설명끄기 Insert 설명키기 Delete'.encode()in strings,'Original hotkey instructions changed')
 report=dict(passed=True,build=101,staticOnly=True,peExecuted=False,executableSha256=EXE_SHA,mapChkSha256=CHK_SHA,instructionWitnesses=witness,originalReadConditions=matches,originalDirectWrites=writes,keyboardGates=gates,limits=['No proof against indirect writes or later self-modification.','Padding is initial zero; direct retail editor writes are one byte.','Modes3/4 are observed retail recipient modes, not implemented native recipient UI.'])
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=True,witnesses=len(witness),originalReads=len(matches),originalDirectWrites=len(writes))))
if __name__=='__main__':main()
