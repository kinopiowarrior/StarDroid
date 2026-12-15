#!/usr/bin/env python3
"""Gate actual authored layered playback scheduling, exact pixels and CPU work."""
from pathlib import Path
import argparse,hashlib,json
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['baseline','candidate']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/menu-animation131.json');a=p.parse_args();b=json.loads((a.baseline/'results.json').read_text());c=json.loads((a.candidate/'results.json').read_text());gates=[]
 def gate(n,v,d=None):gates.append(dict(name=n,passed=bool(v),**({'detail':d}if d is not None else{})))
 gate('Same authored clips and pinned host codec',b['assetsSha256']==c['assetsSha256'] and b['codecSha256']==c['codecSha256'])
 gate('Identical Java workload and JNI instrumentation',b['testSha256']==c['testSha256'])
 gate('Current candidate code matches executed snapshot',all(sha(ROOT/n)==d for n,d in c['sourceSha256'].items()) and all(sha(ROOT/n)==d for n,d in c['testSha256'].items()))
 for label,folder,meta in [('baseline',a.baseline,b),('candidate',a.candidate,c)]:gate(label+' actual JNI library matches executed snapshot',sha(folder/'libmenu131.so')==meta['librarySha256'])
 old={s['scenario']:s for s in b['results']};new={s['scenario']:s for s in c['results']};gate('Both actual main and campaign workloads executed',old.keys()==new.keys()=={'main','campaign'});rows=[]
 for name in sorted(old.keys()&new.keys()):
  x,y=old[name],new[name];gate(name+' every actual layer raster and time exact',x['frameTraceSha256']==y['frameTraceSha256'] and sha(a.baseline/(name+'-frames.jsonl'))==sha(a.candidate/(name+'-frames.jsonl')))
  gate(name+' warm decoder opens reduced by at least half',y['warmOpens']<=x['warmOpens']*.5)
  gate(name+' native plus draw CPU improves more than5percent',y['totalCpuMs']<x['totalCpuMs']*.95)
  gate(name+' no per-frame Bitmap allocation after warmup',y['warmBitmapAllocations']==0 and y['warmBitmapAllocatedBytes']==0)
  gate(name+' bounded decoder count and full workload',y['peakDecoders']<=8 and y['frames']==90 and y['presentedLayers']==y['frames']*y['layers'])
  rows.append({'scenario':name,'baseline':x,'candidate':y,'cpuRatio':y['totalCpuMs']/x['totalCpuMs']})
 tests={str(f.relative_to(ROOT)):sha(f)for f in [Path(__file__),ROOT/'tests/run_menu_layers131.py',ROOT/'tests/menu_layers131.java']};report={'passed':all(g['passed']for g in gates),'gates':gates,'measurements':rows,'sourceSha256':{**c['sourceSha256'],**tests},'baselineSourceSha256':b['sourceSha256'],'measurementBundleSha256':{'baseline':sha(a.baseline/'results.json'),'candidate':sha(a.candidate/'results.json')},'physicalAndroidTested':False,'scope':'Production Hd2Movie scheduling and actual authored WebM pixels through unchanged JNI and pinned libvpx. Primary metric sums native worker thread CPU plus draw/request/copy thread CPU; secondary settled latency includes scheduling.990layer frames match exactly. Host direct-buffer Canvas adapter performs real scratch-to-display copies but does not measure Android GPU submission. Some baseline/final preliminary work overlapped independent compile/correctness jobs; no device-FPS inference is made. Portrait behavior is separately checked by portrait-playback131.'};a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':report['passed'],'gates':len(gates)}));raise SystemExit(0 if report['passed']else 1)
if __name__=='__main__':main()
