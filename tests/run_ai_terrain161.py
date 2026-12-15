#!/usr/bin/env python3
"""Natural duels on unchanged bundled Weave, with independent whole-game repeats."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse, json, struct
from run_ai_duels161 import ROOT, sha, verify, run, write

def terrain_metadata(chk):
 b=chk.read_bytes();d={};i=0
 while i+8<=len(b):
  key,n=struct.unpack_from('<4sI',b,i);i+=8
  if i+n>len(b):raise ValueError('Truncated scenario section')
  d[key]=b[i:i+n];i+=n
 units=[struct.unpack_from('<IHHHHHHBBBBIHHII',d[b'UNIT'],o)for o in range(0,len(d[b'UNIT']),36)]
 return dict(version=struct.unpack('<H',d[b'VER '])[0],type=d[b'TYPE'].decode(),tileset=struct.unpack('<H',d[b'ERA '])[0],dimensions=list(struct.unpack('<HH',d[b'DIM '])),distinctTiles=len(set(struct.unpack('<'+'H'*(len(d[b'MTXM'])//2),d[b'MTXM']))),starts=[dict(owner=u[7],position=[u[1],u[2]])for u in units if u[3]==214],mineralFields=sum(u[3]in(176,177,178)for u in units),mineralAmounts=sorted({u[11]for u in units if u[3]in(176,177,178)}),geysers=sum(u[3]==188 for u in units),gasAmounts=sorted({u[11]for u in units if u[3]==188}),triggerBytes=len(d.get(b'TRIG',b'')),triggersExecuted=False,mode='Brood War only: map declares RAWB/version205 and Desert terrain',limits='Unmodified bundled map; standard non-UMS setup uses slots0/1 and ignores UMS triggers. This is one real terrain layout, not island or random-seed coverage.')

def main():
 ap=argparse.ArgumentParser();ap.add_argument('--data',type=Path,required=True);ap.add_argument('--label',required=True);ap.add_argument('--binary',type=Path,required=True);ap.add_argument('--receipt',type=Path,required=True);a=ap.parse_args()
 out=ROOT/'build-native/ai161';exe=a.binary.resolve();receiptpath=a.receipt.resolve();receipt=json.loads(receiptpath.read_text());mapfile=ROOT/'app/src/main/assets/native/weave.scx';chk=out/'weave161.chk';data=a.data.resolve()
 assert receipt['executableSha256']==sha(exe)
 verify(receipt['dependenciesSha256']);verify(receipt['preprocessedSha256'])
 source={str(p):sha(p)for p in [Path(__file__).resolve(),ROOT/'tests/run_ai_duels161.py',ROOT/'tests/extract_interface46.cpp']}
 inputs={str(p):sha(p)for p in [receiptpath,exe,mapfile,chk,*[data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]}
 jobs=[(first,second,False)for first in range(3)for second in range(3)]+[(race,race,True)for race in range(3)]
 def play(job):
  first,second,repeat=job;label=f'{a.label}-weave-{first}-{second}'+('-repeat'if repeat else'');snapshot=out/(label+'.sav')
  text,step=run(label,[exe,data,mapfile,first,second,1,3,120000,snapshot],out)
  rows=[json.loads(line[7:])for line in text.splitlines()if line.startswith('RESULT ')]
  if step['exitCode']or len(rows)!=1:return dict(job=job,passed=False,step=step,error=text[-5000:])
  return dict(job=job,passed=True,step=step,result=rows[0],snapshot=str(snapshot),snapshotSha256=sha(snapshot))
 with ThreadPoolExecutor(max_workers=3)as pool:results=list(pool.map(play,jobs))
 repeats=[]
 for race in range(3):
  original=next(r for r in results if r['job']==(race,race,False));repeat=next(r for r in results if r['job']==(race,race,True))
  same=original.get('result')==repeat.get('result')and original.get('snapshotSha256')==repeat.get('snapshotSha256')
  repeats.append(dict(race=race,passed=original['passed']and repeat['passed']and same,comparison='Full RESULT object and complete end-snapshot SHA256'))
 verify(source);verify(inputs);verify(receipt['dependenciesSha256'])
 report=dict(build=161,label=a.label,passed=all(r['passed']for r in results)and all(r['passed']for r in repeats),inputsSha256=inputs,sourceSha256=source,compiled=receipt,terrain=terrain_metadata(chk),results=results,independentRepeats=repeats,physicalAndroidTested=False)
 write(out/(a.label+'-terrain161.json'),report)
 print(json.dumps(dict(passed=report['passed'],games=len(results),completed=sum(r.get('result',{}).get('completedNaturally',False)for r in results),frames=sum(r.get('result',{}).get('frames',0)for r in results))))
 if not report['passed']:raise SystemExit(1)
if __name__=='__main__':main()
