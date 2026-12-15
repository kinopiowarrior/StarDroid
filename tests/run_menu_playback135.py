#!/usr/bin/env python3
"""Verify a fresh real-JNI menu run against retained exact authored frame traces."""
from pathlib import Path
import argparse,hashlib,json
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--measurement',type=Path,required=True);p.add_argument('--baseline',type=Path,default=ROOT/'validation/menu-playback133.json');p.add_argument('--report',type=Path,default=ROOT/'validation/menu-playback135.json');a=p.parse_args()
 run=a.measurement;meta=json.loads((run/'results.json').read_text());prior=json.loads(a.baseline.read_text());gates=[]
 def gate(name,value):gates.append(dict(name=name,passed=bool(value)));assert value,name
 gate('Current production source executed',all(sha(ROOT/n)==v for n,v in meta['sourceSha256'].items()))
 gate('Current workload and adapter executed',all(sha(ROOT/n)==v for n,v in meta['testSha256'].items()))
 gate('Exact current JNI library executed',sha(run/'libmenu131.so')==meta['librarySha256'])
 gate('Same pinned codec and actual imported assets',meta['codecSha256']==prior['codecSha256'] and meta['assetsSha256']==prior['assetsSha256'])
 previous={x['scenario']:x for x in prior['results']};current={x['scenario']:x for x in meta['results']}
 gate('Both complete menu workloads',current.keys()==previous.keys()=={'main','campaign'})
 for name,row in current.items():
  gate(name+' actual frame bytes and timestamps unchanged',row['frameTraceSha256']==previous[name]['frameTraceSha256']==sha(run/(name+'-frames.jsonl')))
  gate(name+' full workload passes',row['passed'] and row['frames']==90 and row['presentedLayers']==row['frames']*row['layers'])
  gate(name+' warm playback has no frame allocations or decoder churn',row['warmBitmapAllocations']==0 and row['warmBitmapAllocatedBytes']==0 and row['warmOpens']==row['warmCloses']==0)
  gate(name+' decoder count remains bounded',row['peakDecoders']<=8)
 result={**meta,'passed':True,'testedBuild':135,'gates':gates,'sourceSha256':{**meta['sourceSha256'],**meta['testSha256'],str(Path(__file__).relative_to(ROOT)):sha(Path(__file__)),str(a.baseline.relative_to(ROOT)):sha(a.baseline)},'measurementSha256':sha(run/'results.json'),'physicalAndroidTested':False,'scope':'Fresh135 production Hd2Movie and exact JNI/libvpx decode of990 main/campaign layer frames. Actual raster+timestamp traces match the retained sealed baseline; bounds and allocation/churn behavior are retested. Briefing idle/hover layer placement and rendering are covered by independent frontend-visual135 and menu-asset-registration135, while first-frame prewarm/lifetime is covered by menu-handoff135.','limits':['Hostdirect-buffer Canvas adapter; no AndroidGPU timing, deviceFPS or new speedup claim. Recorded CPU measurements are diagnostic only.']}
 a.report.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({'passed':True,'gates':len(gates),'layerFrames':sum(x['presentedLayers']for x in current.values())}))
if __name__=='__main__':main()
