#!/usr/bin/env python3
"""Verify retained full-engine CPU A/B evidence from run_zoom131.py snapshots."""
import argparse,hashlib,json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ('baseline','candidate','report'):p.add_argument('--'+n,type=Path,required=True)
 a=p.parse_args();b=json.loads((a.baseline/'results.json').read_text());c=json.loads((a.candidate/'results.json').read_text())
 assert set(b['sourceSha256'])==set(c['sourceSha256'])
 differences=[n for n in b['sourceSha256']if b['sourceSha256'][n]!=c['sourceSha256'][n]]
 assert differences==['native/remastered/compositor.h'],differences
 for directory,data in ((a.baseline,b),(a.candidate,c)):
  assert sha(directory/'build/zoom131')==data['executableSha256']
  for result in data['results']:
   assert result['passed'];folder=directory/result['scenario']
   assert sha(folder/'frames.jsonl')==result['frameTraceSha256']
   assert {f.name:sha(f)for f in folder.glob('*.ppm')}==result['captures']
 assert b['classicSha256']==c['classicSha256']and b['assetsSha256']==c['assetsSha256']
 comparisons=[]
 for old,new in zip(b['results'],c['results']):
  for key in ('scenario','sequenceHash','worldSequenceHash','initialWorldHash','finalWorldHash','spriteCacheBytes','captures','counters'):assert old[key]==new[key],(old['scenario'],key)
  assert new['counters']['imageTransientFallback']==new['counters']['detailDrops']==new['counters']['spriteNulls']==0
  comparisons.append({'scenario':old['scenario'],'rasterAndWorldExact':True,'beforeMeanDrawMs':old['meanDrawMs'],'afterMeanDrawMs':new['meanDrawMs'],'beforeP95Ms':old['p95DrawMs'],'afterP95Ms':new['p95DrawMs'],'sequenceHash':new['sequenceHash'],'worldSequenceHash':new['worldSequenceHash'],'spriteCacheBytes':new['spriteCacheBytes'],'counters':new['counters']})
 renderer={n:h for n,h in c['sourceSha256'].items()if n.startswith('native/remastered/')}
 for n,h in renderer.items():assert sha(ROOT/n)==h,('Renderer changed after capture',n)
 scripts=['tests/run_zoom131.py','tests/native_zoom131.cpp','tests/run_hd2_regression130.py','tests/renderer130_stats.h','tests/compare_zoom137.py']
 report={'passed':True,'sourceSha256':{**renderer,**{n:sha(ROOT/n)for n in scripts}},'comparedCommonContextSha256':{n:h for n,h in c['sourceSha256'].items()if n not in differences},'baselineCompositorSha256':b['sourceSha256']['native/remastered/compositor.h'],'classicSha256':c['classicSha256'],'assetSha256':c['assetsSha256'],'comparisons':comparisons,'recordedFramesPerVariant':128,'hardwarePerformanceEvidence':False,
 'scope':'Isolated full native CPU renderer comparison. Both private engine snapshots use identical common simulation/context code; only the delivered compositor versus candidate compositor differs. All128 rendered-frame and simulation sequences, cache/culling counts and retained captures match exactly. This is not a whole-release integration test of later unrelated AI/HUD/input changes. Wall timings were captured under concurrent build load and are exploratory only; no fixed speedup or phone-FPS claim.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
