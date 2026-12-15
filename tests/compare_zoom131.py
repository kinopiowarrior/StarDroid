#!/usr/bin/env python3
"""Predeclared matched full-frame CPU, truecolor sampling, simulation and fallback gates."""
from pathlib import Path
import argparse,hashlib,json
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['baseline','candidate']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/zoom-renderer131.json');a=p.parse_args();b=json.loads((a.baseline/'results.json').read_text());c=json.loads((a.candidate/'results.json').read_text());gates=[]
 def gate(n,v,d=None):gates.append(dict(name=n,passed=bool(v),**({'detail':d}if d is not None else{})))
 gate('Identical authored game and HD data',b['classicSha256']==c['classicSha256'] and b['assetsSha256']==c['assetsSha256'])
 compiled=['tests/native_zoom131.cpp','tests/renderer130_stats.h','tests/run_hd2_regression130.py']
 gate('Identical compiled scene and private instrumentation',all(b['testSha256'][n]==c['testSha256'][n]==sha(ROOT/n)for n in compiled))
 gate('Same compiler and optimized software path',b['compiler']==c['compiler'] and '-O2'in b['flags'] and '-O2'in c['flags'])
 gate('Candidate inputs match current sources',all(sha(ROOT/n)==d for n,d in c['sourceSha256'].items()))
 gate('Current runner matches candidate build',c['testSha256']['tests/run_zoom131.py']==sha(ROOT/'tests/run_zoom131.py'))
 for label,folder,meta in [('baseline',a.baseline,b),('candidate',a.candidate,c)]:gate(label+' exact executable matches measurement',sha(folder/'build/zoom131')==meta['executableSha256'])
 old={r['scenario']:r for r in b['results']};new={r['scenario']:r for r in c['results']};gate('Same four physical viewport workloads',old.keys()==new.keys() and len(old)==4);rows=[]
 for name in sorted(old.keys()&new.keys()):
  x,y=old[name],new[name]
  gate(name+' exact truecolor box-reference visible pixels',x['captures']==y['captures'] and x['sequenceHash']==y['sequenceHash'])
  gate(name+' unchanged simulation each measured frame',x['initialWorldHash']==y['initialWorldHash'] and x['finalWorldHash']==y['finalWorldHash'] and x['worldSequenceHash']==y['worldSequenceHash'])
  gate(name+' unchanged physical viewport and world geometry',all(x[k]==y[k]for k in ['logicalWidth','logicalHeight','physicalWidth','physicalHeight','visiblePhysicalHeight']))
  gate(name+' no spontaneous HD fallback',all(y['counters'][k]==0 for k in ['imageTransientFallback','spriteNulls','detailDrops','detailBadAlloc','terrainNulls']))
  ratio=y['p95DrawMs']/x['p95DrawMs'];gate(name+' p95 nonregression within predeclared10percent',ratio<=1.10,{'ratio':ratio})
  if y['logicalWidth']==2080:
   gate(name+' zoom p95 improves more than5percent',ratio<.95,{'ratio':ratio});gate(name+' avoids unnecessary4x output pixels',x['outputPixels']==y['outputPixels']*4)
  rows.append({'scenario':name,'baselineMeanCpuMs':x['meanDrawMs'],'candidateMeanCpuMs':y['meanDrawMs'],'baselineP95CpuMs':x['p95DrawMs'],'candidateP95CpuMs':y['p95DrawMs'],'p95Ratio':ratio,'baselineOutputPixels':x['outputPixels'],'candidateOutputPixels':y['outputPixels'],'candidateCounters':y['counters'],'referenceCaptures':x['captures'],'candidateCaptures':y['captures']})
 tests={str(f.relative_to(ROOT)):sha(f)for f in [Path(__file__),ROOT/'tests/run_zoom131.py',ROOT/'tests/native_zoom131.cpp',ROOT/'tests/renderer130_stats.h',ROOT/'tests/run_hd2_regression130.py']}
 report={'passed':all(g['passed']for g in gates),'gates':gates,'measurements':rows,'sourceSha256':{**c['sourceSha256'],**tests},'baselineSourceSha256':b['sourceSha256'],'compiledHarnessSha256':{n:c['testSha256'][n]for n in compiled},'baselineRunnerAtCompilationSha256':b['testSha256']['tests/run_zoom131.py'],'measurementBundleSha256':{'baseline':sha(a.baseline/'results.json'),'candidate':sha(a.candidate/'results.json')},'physicalAndroidTested':False,'limitations':['Host full-native frame CPU, not Android FPS/GPU/power. Same2080x960 physical viewport and exact world/input geometry at100percent/50percent zoom.','Zoom1x deliberately uses truecolor four-sample box filtering. Exact oracle is independent box downsampling of original2x HD samples, not the prior Android Canvas bilinear(default) or nearest(SmoothGraphics off) output.','Pixels under the unconditional physical row752 HUD clip are excluded from the displayed-raster oracle; one extra source guard row preserves Canvas filtering.','The runner scope description was corrected after initial baseline compilation to identify prior default bilinear filtering; compiled C++ scene, counter adapter and flags remain identical.','Final baseline timings are the clean adjacent rerun; initial overlapping-DDS measurements remain archived separately.']};a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':report['passed'],'gates':len(gates),'failed':[g['name']for g in gates if not g['passed']]}));raise SystemExit(0 if report['passed']else 1)
if __name__=='__main__':main()
