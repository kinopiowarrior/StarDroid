#!/usr/bin/env python3
"""Check that admitted real recordings have only the observed recent-death misses."""
import hashlib,json,re
from pathlib import Path
root=Path(__file__).resolve().parents[1]
path=root/'validation/replay159.json';report=json.loads(path.read_text());text=report['log']
assert report['passed']
rows={m.group(1):{k:int(v) for k,v in re.findall(r'(\w+)=(-?\d+)',m.group(2))} for m in re.finditer(r'^PLAYED (\w+) (.*)$',text,re.M)}
assert set(rows)=={'example','broken_tags'}
assert rows['example']['selections']==1391 and rows['example']['misses']==0 and rows['example']['wrongOwners']==0
assert rows['broken_tags']['selections']==1374 and rows['broken_tags']['misses']==3 and rows['broken_tags']['wrongOwners']==0
misses=[{k:int(v) for k,v in re.findall(r'(\w+)=(-?\d+)',m.group(1))} for m in re.finditer(r'^MISS broken_tags (.*)$',text,re.M)]
assert len(misses)==3
for miss in misses:
 assert miss['order']==0 and miss['sprite']==1 and miss['wantedGen']==miss['currentGen']
 assert 1<=miss['frame']-miss['lastAlive']<=3
for name in ['LastReplay','stryker','stryker2','stryker3']:
 assert 'PASS unsupported profile rejected: '+name+'\n' in text
for name in rows:assert 'PASS '+name+' repeated playback + seek parity\n' in text
report['commandReferenceAudit']={'passed':True,'sourceSha256':{str(Path(__file__).resolve()):hashlib.sha256(Path(__file__).read_bytes()).hexdigest()},'rows':rows,'recentDeathMisses':misses,'interpretation':'All three missed references retain the expected generation and refer to units that entered Die 1–3 frames earlier; no wrong-owner multi-unit selection members. This is command consistency evidence, not a full retail state oracle.'}
path.write_text(json.dumps(report,indent=2)+'\n')
print('PASS admitted replay reference audit: 0 unexplained misses, 0 wrong-owner multi-select members')
