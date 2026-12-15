#!/usr/bin/env python3
"""Validate automatic161 recovery from genuine natural160 deadlocks."""
import argparse,json
from pathlib import Path
from run_ai_duels161 import ROOT,sha,write,run,verify
ap=argparse.ArgumentParser();ap.add_argument('--data',type=Path,required=True);ap.add_argument('--label',default='anchored');a=ap.parse_args();out=ROOT/'build-native/ai161';data=a.data.resolve();exe=out/('duels161-'+a.label);rp=out/(a.label+'-compiled161.json');receipt=json.loads(rp.read_text())
assert sha(exe)==receipt['executableSha256'];verify(receipt['dependenciesSha256']);verify(receipt['preprocessedSha256'])
source={str(p):sha(p)for p in [Path(__file__).resolve(),ROOT/'tests/run_ai_duels161.py']};inputs={str(p):sha(p)for p in [rp,*[data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],out/'baseline-across-1-2-0-3.sav',out/'baseline-near-2-1-0-3.sav',out/'maps/duel161-across.scx',out/'maps/duel161-near.scx']}
text,step=run('recovery161',[exe,data,'recovery',out/'maps',out],out)
rows=[json.loads(l[10:])for l in text.splitlines()if l.startswith('RECOVERED ')];summary=[json.loads(l[10:])for l in text.splitlines()if l.startswith('SUPPLY161 ')]
verify(source);verify(inputs);verify(receipt['dependenciesSha256']);passed=step['exitCode']==0 and len(rows)==2 and len(summary)==1 and summary[0]['passed']
write(out/'recovery161.json',dict(passed=passed,results=rows,result=summary[0]if summary else{},step=step,output=text,sourceSha256=source,inputsSha256=inputs,compiled=receipt,physicalAndroidTested=False))
print(text,end='')
if not passed:raise SystemExit(1)
