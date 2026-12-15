#!/usr/bin/env python3
"""Gate full-render pixels against an independent order oracle; time raw production."""
from pathlib import Path
import argparse, ast, hashlib, json
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def pixels(path):
 header,width_height,depth,data=path.read_bytes().split(b'\n',3)
 assert header==b'P6' and depth==b'255'
 width,height=map(int,width_height.split());out=np.frombuffer(data,dtype=np.uint8);assert out.size==width*height*3
 return out.reshape(height,width,3)
def differences(a,b):
 x,y=pixels(a),pixels(b);assert x.shape==y.shape
 return int(np.count_nonzero(np.any(x!=y,axis=2)))
def tree_hashes(root):return {str(f.relative_to(root)):sha(f) for f in root.rglob('*') if f.is_file()}
def current_bindings(bindings):return all((ROOT/n).is_file() and sha(ROOT/n)==d for n,d in bindings.items())
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['baseline','candidate','raster-reference']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/renderer-regression130.json');args=p.parse_args()
 baseline=json.loads((args.baseline/'results.json').read_text());candidate=json.loads((args.candidate/'results.json').read_text());reference=json.loads((args.raster_reference/'results.json').read_text());gates=[]
 def gate(name,condition,detail=None):gates.append({'name':name,'passed':bool(condition),**({'detail':detail} if detail is not None else {})})
 def key(s):return(s['mode'],s['width'],s['height'])
 b={key(s):s for s in baseline['scenarios']};c={key(s):s for s in candidate['scenarios']};r={key(s):s for s in reference['scenarios']}
 gate('Identical scenario set',b.keys()==c.keys()==r.keys())
 gate('Identical original game and HD assets',baseline['classicSha256']==candidate['classicSha256']==reference['classicSha256'] and baseline['assetSha256']==candidate['assetSha256']==reference['assetSha256'])
 gate('Identical compiled scene and instrumentation declarations',baseline['testSha256']==candidate['testSha256']==reference['testSha256'])
 gate('Same compiler and O2 software-render path',baseline['compiler']==candidate['compiler']==reference['compiler'] and all('-O2' in x['flags'] for x in [baseline,candidate,reference]))
 gate('Current candidate sources match compiled snapshot',current_bindings(candidate['sourceSha256']))
 gate('Current harness matches all executed binaries',current_bindings(candidate['testSha256']))
 for label,folder,meta in [('baseline',args.baseline,baseline),('candidate',args.candidate,candidate),('reference',args.raster_reference,reference)]:
  gate(label+' executable and capture hashes match executed bundle',sha(folder/'build/renderer130')==meta['executableSha256'] and all(sha(folder/f"{s['mode']}-{s['width']}x{s['height']}"/name)==digest for s in meta['scenarios'] for name,digest in s['captures'].items()))
 before=tree_hashes(args.baseline/'source');after=tree_hashes(args.raster_reference/'source')
 gate('Reference contains unchanged original renderer, decoder and compositor',before.keys()==after.keys() and [n for n in before if before[n]!=after[n]]==['native-engine/ui/ui.h'] and before==reference['baselineInstrumentedSourceSha256'] and after==reference['referenceInstrumentedSourceSha256'] and reference['sourceSha256']==baseline['sourceSha256'] and reference.get('referenceOnly') is True)
 helper=ROOT/'tests/build_hd2_order_reference130.py'
 oracle=next(ast.literal_eval(n.value) for n in ast.walk(ast.parse(helper.read_text())) if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='oracle' for t in n.targets))
 old_ui=(args.baseline/'source/native-engine/ui/ui.h').read_text();new_ui=(args.raster_reference/'source/native-engine/ui/ui.h').read_text();needle='std::sort(sorted_sprites.begin(),sorted_sprites.end());'
 gate('Reference changes exactly the independent contiguous-address sort hunk',old_ui.count(needle)==1 and old_ui.replace(needle,oracle)==new_ui and 'offset_for(' not in oracle and 'index_for(offset)' in oracle and 'std::make_pair' in oracle)
 order_path=ROOT/'validation/sprite-order130.json';order=json.loads(order_path.read_text())
 gate('Production sort passes independently bound relocation oracle',order['passed'] and current_bindings(order['sourceSha256']) and order['poolEntries']==70536 and order['relocatedLayouts']==10 and order['oldPointerOrderChanges']>0)
 rows=[];improved=0;fault_results=[];raw_differences=[];traces=[]
 for name in sorted(b.keys()&c.keys()&r.keys()):
  old,new,ref=b[name],c[name],r[name];label=f'{name[0]} {name[1]}x{name[2]}';folder=f'{name[0]}-{name[1]}x{name[2]}'
  gate(label+' preserves initial and final simulation state',old['initialWorldHash']==new['initialWorldHash']==ref['initialWorldHash'] and old['finalWorldHash']==new['finalWorldHash']==ref['finalWorldHash'])
  gate(label+' has stable paused rasters',old['pausedRasterChanges']==new['pausedRasterChanges']==ref['pausedRasterChanges']==0)
  gate(label+' has no unexpected warm fallback',all(new['warmCounters'][field]==0 for field in ['imageTransientFallback','spriteNulls','detailDrops','detailBadAlloc','terrainNulls']))
  normal=name[0]!='fault'
  if normal:
   gate(label+' retains exact independent-reference full-render pixels',ref['captures']==new['captures'] and ref['sequenceHash']==new['sequenceHash'])
   gate(label+' has no cold transient fallback',all(new['coldCounters'][field]==0 for field in ['imageTransientFallback','spriteNulls','detailDrops','detailBadAlloc','terrainNulls']))
   ratio=new['p95DrawMs']/old['p95DrawMs'];gate(label+' p95 stays within predeclared 10 percent host-noise ceiling',ratio<=1.10,{'ratio':ratio})
   improved+=ratio<.95
  else:
   old_diff=differences(args.baseline/folder/'cold.ppm',args.baseline/folder/'warm.ppm');new_diff=differences(args.candidate/folder/'cold.ppm',args.candidate/folder/'warm.ppm');ref_diff=differences(args.raster_reference/folder/'cold.ppm',args.raster_reference/folder/'warm.ppm')
   gate(label+' reproduces raw baseline whole-frame loss with one injected failure',old['coldCounters']['injectedFaults']==1 and old['coldCounters']['detailDrops']==1)
   gate(label+' reproduces reference whole-frame loss with one injected failure',ref['coldCounters']['injectedFaults']==1 and ref['coldCounters']['detailDrops']==1)
   gate(label+' candidate retains active detail after same injected failure',new['coldCounters']['injectedFaults']==1 and new['coldCounters']['detailDrops']==0)
   old_cold,old_warm=pixels(args.baseline/folder/'cold.ppm'),pixels(args.baseline/folder/'warm.ppm');new_cold,new_warm=pixels(args.candidate/folder/'cold.ppm'),pixels(args.candidate/folder/'warm.ppm');ref_cold,ref_warm=pixels(args.raster_reference/folder/'cold.ppm'),pixels(args.raster_reference/folder/'warm.ppm');top=new_cold.shape[0]//4
   gate(label+' retains exact previously drawn top-quarter pixels',np.array_equal(new_cold[:top],new_warm[:top]) and np.array_equal(new_cold[:top],ref_warm[:top]) and not np.array_equal(old_cold[:top],old_warm[:top]) and not np.array_equal(ref_cold[:top],ref_warm[:top]))
   gate(label+' confines raster damage to less than half of raw baseline and reference',old_diff>0 and ref_diff>0 and new_diff<=min(old_diff,ref_diff)*.50,{'baselineChangedPixels':old_diff,'referenceChangedPixels':ref_diff,'candidateChangedPixels':new_diff})
   gate(label+' returns to exact reference warm raster',ref['warmHash']==new['warmHash'] and ref['sequenceHash']==new['sequenceHash'] and all(ref['captures'][n]==d for n,d in new['captures'].items() if n!='cold.ppm'))
   fault_results.append({'scenario':label,'baselineChangedPixels':old_diff,'referenceChangedPixels':ref_diff,'candidateChangedPixels':new_diff,'baselineColdCounters':old['coldCounters'],'referenceColdCounters':ref['coldCounters'],'candidateColdCounters':new['coldCounters']})
  raw_differences.append({'scenario':label,'rawBaselineSequenceMatches':old['sequenceHash']==new['sequenceHash'],'changedCapturedPixels':{n:differences(args.baseline/folder/n,args.candidate/folder/n) for n in new['captures']},'reason':'Fault cold capture includes injected allocation recovery; other differences are the independently verified correction from heap-address ties to contiguous-pool ties.' if not normal else 'Independent canonical reference matches exactly; changed raw baseline pixels are caused solely by the corrected tie order.'})
  traces.append({'scenario':label,'candidateColdCounters':new['coldCounters'],'candidateWarmCounters':new['warmCounters'],'referenceCaptures':ref['captures'],'candidateCaptures':new['captures'],'referenceSequenceHash':ref['sequenceHash'],'candidateSequenceHash':new['sequenceHash'],'initialWorldHash':new['initialWorldHash'],'finalWorldHash':new['finalWorldHash']})
  rows.append({'scenario':label,'baselineMeanCpuDrawMs':old['meanDrawMs'],'candidateMeanCpuDrawMs':new['meanDrawMs'],'meanRatio':new['meanDrawMs']/old['meanDrawMs'],'baselineP95CpuDrawMs':old['p95DrawMs'],'candidateP95CpuDrawMs':new['p95DrawMs'],'p95Ratio':new['p95DrawMs']/old['p95DrawMs'],'baselineSpriteCacheBytes':old['spriteCacheBytes'],'candidateSpriteCacheBytes':new['spriteCacheBytes'],'baselineWarmLoads':old['spriteWarmLoads'],'candidateWarmLoads':new['spriteWarmLoads'],'baselineWarmEvictions':old['spriteWarmEvictions'],'candidateWarmEvictions':new['spriteWarmEvictions']})
 gate('At least four natural scenarios improve p95 by more than five percent',improved>=4,{'improvedScenarios':improved})
 passed=all(item['passed'] for item in gates)
 report={'passed':passed,'gates':gates,'measurements':rows,'faultInjection':fault_results,'rasterAndFallbackEvidence':traces,'rawBaselinePixelDifferences':raw_differences,'candidateSourceSha256':candidate['sourceSha256'],'baselineSourceSha256':baseline['sourceSha256'],'testSha256':{str(f.relative_to(ROOT)):sha(f) for f in [Path(__file__),ROOT/'tests/run_hd2_regression130.py',ROOT/'tests/native_hd2_regression130.cpp',ROOT/'tests/renderer130_stats.h',helper,ROOT/'tests/trace_hd2_order130.py']},'measurementBundleSha256':{'baseline':sha(args.baseline/'results.json'),'candidate':sha(args.candidate/'results.json'),'rasterReference':sha(args.raster_reference/'results.json')},'rasterReference':{'productionVersion':'1.6.3','changedFiles':['native-engine/ui/ui.h'],'mechanism':reference['referenceMechanism'],'baselineStageSha256':before,'referenceStageSha256':after,'helperAtConstructionSha256':reference['oracleHelperSha256'],'referenceTimingsUsed':False,'relocationOrderReport':'validation/sprite-order130.json','relocationOrderReportSha256':sha(order_path)},'hostCompiler':candidate['compiler'],'framesPerScenario':32,'nativeAndroidPerformanceMeasured':False,'limitations':['Host CPU draw timing, not Android FPS or power measurement. All ratios use untouched production 1.6.3, never the reference build.','User mission/device unspecified; representative deterministic mixed-unit and Jungle water/terrain scenes are used.','Natural host workloads did not reproduce spontaneous flicker. Allocation-pressure fault is injected and explicitly distinguished.','Raw 1.6.3 pixels are not all preserved: its address-dependent sprite ties were corrected. Exact pixel gates use the independently constructed contiguous-pool order oracle on otherwise unchanged 1.6.3 code.','Private test-only counters instrument copied source trees; no diagnostic wrappers enter shipped production.','Timing gates use a predeclared 10 percent nonregression ceiling and require at least four natural workloads to improve p95 more than five percent.']}
 report['sourceSha256']={**report['candidateSourceSha256'],**report['testSha256']}
 args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':passed,'gates':len(gates),'failed':[x['name'] for x in gates if not x['passed']],'report':str(args.report)}));raise SystemExit(0 if passed else 1)
if __name__=='__main__':main()
