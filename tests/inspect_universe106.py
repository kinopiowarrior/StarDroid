#!/usr/bin/env python3
"""Verify unchanged Universe startup data and the classic Wait address consumer."""
from pathlib import Path
import argparse,hashlib,json,struct,re
from inspect_eud_data99 import Image
EXE_SHA='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
WIRE_SHA='251875cab643c6e396eb72afd79783613f97ca77c7a065be7a460d73d1df00b6'
BASE=0x191943c8
WITNESSES=[(0x512810,'50524c00','Action4 dispatches the classic Wait handler.'),(0x4c5251,'8b35b00965008a86b809650084c07536','Wait reads full current-player DWORD then indexes its active flag by one byte per player.'),(0x4c5284,'8b510c8914b5800965008886b809650008411c','Wait stores the authored duration through currentPlayer*4+0x650980 and sets the indexed flag.')]
def sha(b):return hashlib.sha256(b).hexdigest()
def need(v,s):
 if not v:raise ValueError(s)
def strings(chk):
 at=0;result=None
 while at+8<=len(chk):
  tag,n=struct.unpack_from('<4sI',chk,at);at+=8
  if at+n>len(chk):break # Match the native reader: retain complete sections before authored trailing data.
  if tag in (b'STR ',b'STRx'):result=chk[at:at+n]
  at+=n
 need(result is not None,'Missing original strings');return result
def action(b,at):return struct.unpack_from('<6IH4BH',b,at-BASE)
def condition(b,at):return struct.unpack_from('<3IH4BH',b,at-BASE)
def target(a):return(0x58a364+4*a[4]+48*a[6])&0xffffffff
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--trace-dir',type=Path,required=True);p.add_argument('--wireframe-reference',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args();raw=a.reference.read_bytes();need(sha(raw)==EXE_SHA,'Wrong retail executable');image=Image(raw);w=[]
 for address,expected,meaning in WITNESSES:
  actual=image.bytes(address,len(bytes.fromhex(expected)));need(actual.hex()==expected,meaning);w.append(dict(address=hex(address),bytes=expected,sha256=sha(actual),meaning=meaning))
 source=a.wireframe_reference.read_bytes();need(sha(source)==WIRE_SHA,'Wrong pinned eudplib wireframe source');need(hashlib.sha1(b'blob '+str(len(source)).encode()+b'\0'+source).hexdigest()=='7077696c45bad3a446c8d3354965faef7516df8f','Wrong Git blob')
 for token in (b'ut.EPD(0x68C204)',b'c.MemoryEPD(0, c.Exactly, 0)',b'wirefram.AddNumber(1)',b'c.SetMemory(check_64bit + 4, c.SetTo, 2)',b'def Is64BitWireframe()'):need(token in source,'Missing primary detector expression')
 rows=[]
 for name in ('classic','modern'):
  prefix=a.trace_dir/name;chk=prefix.with_name(name+'-original.chk').read_bytes();need(sha(chk)=='bcc3cbf48e83ca3d9a96dc80394e01f57bea445d38bab45d22c7e84c31628e1f','Original CHK bytes differ');original=strings(chk);live=prefix.with_name(name+'-strings.bin').read_bytes();log=prefix.with_suffix('.log').read_text();grp=prefix.with_name(name+'-wire0.grp').read_bytes();need(sha(grp)=='2d489ca3969f8e2c1de85e12c45ba94a921ab011494b2a9b0c94c29f35bcb15c','Unexpected loaded classic wireframe asset')
  need(struct.unpack_from('<I',grp,12)[0]==0x02070000,'Classic GRP detector bytes differ')
  detector=condition(live,0x1a1b3650);need(detector[:6]==(0,0x1c29d72a,0,0,10,15),'Live detector differs');need((0x58a364+detector[1]*4)&0xffffffff==0x7100000c,'Detector target differs')
  guard=condition(live,0x1a1d9b0c);need(guard==condition(original,0x1a1d9b0c)==(8,0x6349203,1,0,0,15,0,0,0x4353),'Original guard differs');need(struct.unpack_from('<I',live,0x1a1d9b08-BASE)[0]==0x193019f4,'Guard fallthrough is not the rejected node')
  skip=action(original,0x1a1d9b04+328);need(target(skip)==0x1a1d9b08 and skip[5]==0x19809584,'Guard true branch does not skip rejected node')
  mode=struct.unpack_from('<I',live,0x192aeb70-BASE)[0];need(mode==0x200 and not(mode&8),'Layout flag is unexpectedly set')
  setter=action(original,0x1a4f8828+328);need(target(setter)==0x192aeb70 and setter[0]==setter[5]==8 and setter[11]==0x4353,'Original layout-flag setter differs')
  constants=[]
  for origin,intermediate,final,value in ((0x192d5dc4,0x1a3949d8,0x19301b50,0xffff1571),(0x192d5de4,0x1a394a20,0x19301b68,0x80000000)):
   first=action(original,origin);need(target(first)==intermediate and first[5]==value and first[7:9]==(45,7),'Original authored constant assignment differs')
   writer=action(live,intermediate-20);need(target(writer)==final and writer[5]==value and writer[7:9]==(45,7),'Live constant-forwarding action differs')
   need(re.search(r'WRITE frame=2 owner=0 node=[0-9a-f]+ target='+f'{intermediate:08x}'+r'.* result='+f'{value:08x}',log),'Original constant assignment not observed')
   need(re.search(r'WRITE frame=2 owner=0 node=[0-9a-f]+ target='+f'{final:08x}'+r'.* result='+f'{value:08x}',log),'Live forwarding assignment not observed')
   constants.append(dict(originalAction=hex(origin),forwardedThrough=hex(intermediate),destination=hex(final),value=hex(value)))
  cp=action(live,0x193019f4+328);wait=action(live,0x193019f4+360);need(target(cp)==0x6509b0 and cp[5]==0xffff1571 and cp[7:9]==(45,7),'Current-player assignment differs');need(wait[3]==0x80000000 and wait[7]==4,'Wait action differs')
  need('address=7100000c raw=02070000' in log and 'address=192aeb70 raw=00000200 mask=00000008' in log,'Actual detector/guard execution missing');need('node=1a4f8828' not in log,'Unsupported inference: setter actually executed')
  need('BOUNDARY EUD compatibility: unsupported action player context at 0xFFFF1571 (trigger 0x193019F4, player 1, frame 2).'in log,'Expected boundary missing')
  rows.append(dict(profile=name,engineVersion=int(re.search(r'CONFIG engine=(\d+)',log)[1]),frame=2,logSha256=sha(log.encode()),originalChkSha256=sha(prefix.with_name(name+'-original.chk').read_bytes()),originalStringsSha256=sha(original),liveStringsSha256=sha(live),wireframeAssetSha256=sha(grp),detectorAddress='0x7100000c',detectorValue='0x02070000',guardFlag='0x8',guardWord=hex(mode),authoredConstants=constants,rawCurrentPlayer='0xffff1571',waitDuration='0x80000000'))
 timer=(0x650980+0xffff1571*4)&0xffffffff;flag=(0x6509b8+0xffff1571)&0xffffffff;need(timer==0x615f44 and flag==0x641f29,'Indexed address arithmetic differs');need(divmod(timer-0x59cca8,336)==(1477,12),'Timer alias is not classic CUnit1477+0x0c')
 report=dict(investigationBuild=106,testedBuild=rows[0]['engineVersion'],passed=True,diagnosticOnly=True,compatibilityPassed=False,retailExecution=False,retailExecutableSha256=EXE_SHA,witnesses=w,profiles=rows,retailWaitAliases=dict(flagAddress=hex(flag),timerAddress=hex(timer),unitIndex=1477,unitOffset='0xc',field='sprite pointer'),primaryReference=dict(url='https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/eudlib/wireframe/wireframe.py',sha256=WIRE_SHA,gitBlobSha='7077696c45bad3a446c8d3354965faef7516df8f'),sourceSha256={str(Path('tests')/Path(__file__).name):sha(Path(__file__).read_bytes()),'tests/inspect_eud_data99.py':sha(Path(__file__).with_name('inspect_eud_data99.py').read_bytes())},conclusion='The original program takes its out-of-range Wait branch after the actual classic GRP layout fails the zero-word detector. The matching public detector identifies 64-bit wireframes; exact original map source/intent and 64-bit execution remain unverified. No safe bounded classic compatibility patch is established.')
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=True,diagnosticOnly=True,compatibilityPassed=False,profiles=len(rows),retailWitnesses=len(w))));return 0
if __name__=='__main__':raise SystemExit(main())
