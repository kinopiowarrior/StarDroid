#!/usr/bin/env python3
"""Summarize source-bound natural controls, candidate games and the two regressions."""
from pathlib import Path
import argparse,json,re
from run_ai_duels161 import ROOT,sha,write,verify

def load(p):
 d=json.loads(p.read_text());assert d['passed'],p;return d

def key(row,terrain=False):
 r=row['result'];return tuple(row['job']) if terrain else (r['layout'],*r['races'],r['expansion'],r['difficulty'])

def summarize(report):
 rows=[r['result']for r in report['results']]
 return dict(games=len(rows),frames=sum(r['frames']for r in rows),naturalEndings=sum(r['completedNaturally']for r in rows),timeCaps=sum(not r['completedNaturally']for r in rows),checkpointContinuations=sum(r['continuationFrames']for r in rows),maxIdleMinerGap=max(p['longestIdleMinerGap']for r in rows for p in r['players']))

def observations(report):
 out=[]
 for row in report['results']:
  r=row['result'];path=Path(row['step']['log']);assert sha(path)==row['step']['logSha256']
  assert sha(row.get('snapshot',r.get('snapshot')))==row.get('snapshotSha256',r.get('snapshotSha256'))
  samples={}
  for l in path.read_text().splitlines():
   if l.startswith('SAMPLE '):
    x=json.loads(l[7:]);samples.setdefault(x['frame'],{})[x['owner']]=x['state']['deaths']
  last=0;previous=0
  for frame,owners in sorted(samples.items()):
   if len(owners)!=2:continue
   current=sum(owners.values())
   if current!=previous:last=frame
   previous=current
  end=sum(p['end']['deaths']for p in r['players'])
  if end!=previous:last=r['frames']
  out.append(dict(job=row['job'],endedNaturally=r['completedNaturally'],frames=r['frames'],deathsBothPlayers=end,lastObservedDeathChangeFrame=last,noDeathChangeTailFrames=r['frames']-last,stockAttackLaunchCounters=[p['end']['attacks']for p in r['players']],remainingArmy=[p['end']['army']for p in r['players']],remainingUnclaimedMinerals=[p['end']['unclaimedMinerals']for p in r['players']],limit='Death counts sampled every2400 frames; no-death intervals do not establish lack of damage, targeting, movement or a bug. Stock launch counters are summed over towns; they do not count individual weapon attacks.'))
 return out

def compare(old,new,terrain=False):
 assert len(old['results'])==len(new['results'])
 assert {key(r,terrain)for r in old['results']}=={key(r,terrain)for r in new['results']}
 old={key(r,terrain):r['result']for r in old['results']};opening=[];hard=[];changed=[]
 for row in new['results']:
  k=key(row,terrain);a=old[k];b=row['result'];projection=b['openingCompatibilityHash']
  if projection!='0':opening.append(dict(job=row['job'],passed=projection==a['milestones'][0]))
  if b['difficulty']==2:hard.append(dict(job=row['job'],passed=all(a[x]==b[x]for x in ('frames','outcome','endHash','milestones','players'))))
  if a['frames']!=b['frames']or a['outcome']!=b['outcome']or a['players']!=b['players']:changed.append(row['job'])
 assert len(opening)==len(new['results']),'Missing frame8000 projection in this matrix'
 return dict(healthyOpeningProjection=opening,hardUnchanged=hard,changedRecordedResults=changed,projectionExplanation='At frame8000, only when no watch exists, candidate temporarily removes the161 policy hash tag around hashing only. It does not simulate under the old policy. Matching baseline8000 synchronized-state hashes cover world, RNG and prior AI state. Campaign/UMS/Hard have no new policy tag. Raw Original161 hashes intentionally differ even before recovery.')

def main():
 ap=argparse.ArgumentParser();ap.add_argument('--label',default='anchored');a=ap.parse_args();out=ROOT/'build-native/ai161'
 paths={k:out/n for k,n in dict(baselineFlat='baseline-survey161.json',baselineTerrain='baseline-terrain161.json',candidateFlat=a.label+'-survey161.json',candidateTerrain=a.label+'-terrain161.json',recovery='recovery161.json',baselineDiagnostics='diagnostics161.json').items()}
 reports={k:load(p)for k,p in paths.items()};flat=reports['candidateFlat'];terrain=reports['candidateTerrain'];recovery=reports['recovery']
 expectedFlat={(layout,x,y,bw,3)for layout in ('diagonal','across','near')for bw in (0,1)for x in range(3)for y in range(3)}|{('diagonal',race,race,bw,2)for bw in (0,1)for race in range(3)}
 expectedTerrain={(x,y,False)for x in range(3)for y in range(3)}|{(race,race,True)for race in range(3)}
 for name in ('baselineFlat','candidateFlat','baselineTerrain','candidateTerrain'):
  r=reports[name];expected=expectedTerrain if name.endswith('Terrain')else expectedFlat
  assert len(r['results'])==len(expected)and{tuple(x['job'])for x in r['results']}==expected,'Incomplete matrix: '+name
  assert all(x['passed']and x['step']['exitCode']==0 for x in r['results'])
  if name.endswith('Terrain'):
   assert len(r['independentRepeats'])==3 and{x['race']for x in r['independentRepeats']}=={0,1,2}and all(x['passed']for x in r['independentRepeats'])
 assert len(recovery['results'])==2 and{x['race']for x in recovery['results']}=={1,2}
 assert recovery['result']['natural160StallsRecovered']==2 and recovery['result']['schema']==25
 assert all(x['supply']>x['oldSupply']and x['attacks']>x['oldAttacks']and x['frames']==6000 for x in recovery['results'])
 for name in ('baselineFlat','baselineTerrain'):
  r=reports[name];verify(r['compiled']['dependenciesSha256']);verify(r['compiled']['preprocessedSha256']);verify(r['inputsSha256'])
  assert sha(out/'duels161-baseline')==r['compiled']['executableSha256']
 assert sha(out/('duels161-'+a.label))==flat['compiled']['executableSha256']
 for r in(flat,terrain,recovery):
  verify(r['compiled']['dependenciesSha256']);verify(r['compiled']['preprocessedSha256']);verify(r['sourceSha256']);verify(r['inputsSha256'])
  assert r['compiled']['executableSha256']==flat['compiled']['executableSha256']
 diagnostics=reports['baselineDiagnostics']
 for field in ('sourceSha256','inputsSha256','dependenciesSha256','compiledArtifactsSha256'):verify(diagnostics[field])
 verify(diagnostics['compiledProduction']['dependenciesSha256']);verify(diagnostics['compiledProduction']['preprocessedSha256'])
 for step in diagnostics['steps']+[r['step']for r in diagnostics['results']]:assert sha(step['log'])==step['logSha256']
 assert sha(out/'diagnose161')==diagnostics['executableSha256']
 comparisons={k:compare(reports['baseline'+k],reports['candidate'+k],k=='Terrain')for k in('Flat','Terrain')}
 assert all(x['passed']for c in comparisons.values()for x in c['healthyOpeningProjection']+c['hardUnchanged'])
 traceReceipt=json.loads((out/'trace2-compiled161.json').read_text());verify(traceReceipt['preprocessedSha256']);assert sha(out/'duels161-trace2')==traceReceipt['executableSha256']
 traceLog=out/'trace2-recovery161.log';trace=[]
 for line in traceLog.read_text().splitlines():
  if line.startswith('WATCH '):
   values=dict(re.findall(r'(\w+)=([^ ]+)',line));frame=int(values['frame'])
   if 120241<=frame<=120384:trace.append(values)
 assert len(trace)==144 and all(r['target']=='656,3264'and r['type']=='109'and r['dep']=='1'and r['noint']=='0'and r['nobrk']=='0'for r in trace)
 points=[list(map(int,r['pos'].split(',')))for r in trace];assert min(p[0]for p in points)==570 and max(p[0]for p in points)==596 and{p[1]for p in points}=={3450}
 developmentDiagnosis=dict(note='Historical diagnosis, separate from final automatic-policy validation. Frozen preprocessed source and executable bind the initial exact-position-watch trace; its production source was superseded by the final32px-anchor fix.',collisionTrace=dict(log=str(traceLog),logSha256=sha(traceLog),receiptSha256=sha(out/'trace2-compiled161.json'),preprocessedSha256=traceReceipt['preprocessedSha256'],executableSha256=traceReceipt['executableSha256'],frames=144,xRange=[570,596],y=3450,target=[656,3264],flagsConstant=True),baselineExtendedObservations=[])
 for name in ('terran','protoss'):
  p=out/('inspect-funded-'+name+'30000.log');text=p.read_text();assert 'frame=150000'in text and 'FAIL 'not in text
  developmentDiagnosis['baselineExtendedObservations'].append(dict(log=str(p),sha256=sha(p),additionalFrames=30000,baselineExecutableSha256=reports['baselineFlat']['compiled']['executableSha256']))
 sources=['tests/collate_ai161.py','tests/run_ai_duels161.py','tests/native_ai_duels161.cpp','tests/native_ai_supply161.h','tests/run_ai_terrain161.py','tests/run_ai_recovery161.py','tests/run_ai_diagnose161.py','tests/native_ai_diagnose161.cpp','tests/create_ai_duels161.py','tests/native_retained161.h','scripts/prepare_native.py','patches/native-ai161.patch','native-engine/web/campaign_ai.h','native/save_state.h','native/multiplayer.h','native/replay.h','docs/ORIGINAL_AI161.md']
 result=dict(build=161,passed=True,sourceSha256={p:sha(ROOT/p)for p in sources},inputsSha256={str(p):sha(p)for p in paths.values()},summary={k:summarize(reports[k])for k in('baselineFlat','baselineTerrain','candidateFlat','candidateTerrain')},comparisons=comparisons,observations={k:observations(reports[k])for k in('baselineFlat','baselineTerrain','candidateFlat','candidateTerrain')},automaticSupplyRecovery=recovery,developmentDiagnosis=developmentDiagnosis,baselineDiagnostics=reports['baselineDiagnostics'],baseline=dict(flat=reports['baselineFlat'],terrain=reports['baselineTerrain']),candidate=dict(flat=flat,terrain=terrain),limitations=['Actual engine simulations on a host; no Android gameplay or performance claim.','Three authored connected flat layouts plus one unchanged bundled terrain; no random-seed, island, arbitrary-map or full-campaign coverage.','Time caps, exhausted-resource waits, transport limitations, neutral barriers and stock-script waits are not automatically classified as defects.','The historical longestCombatGap field measures own deaths only. The separate paired-death observations combine both players but still do not measure all combat activity.','Only unpaid Terran/Protoss supply placements that fail to advance one32-pixel tile for480 frames after mineral depletion at an owned town are recovered. No stock strategy, attack budget, map blocker or campaign script is changed.'],physicalAndroidTested=False)
 write(ROOT/'validation/ai-duels161.json',result);print(json.dumps(result['summary'],indent=2))
if __name__=='__main__':main()
