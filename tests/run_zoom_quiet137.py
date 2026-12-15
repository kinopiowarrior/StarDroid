#!/usr/bin/env python3
"""One ABBA CPU composition rerun at50% zoom, with raw frame samples."""
import argparse,hashlib,json,os,shutil,statistics,subprocess,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def replace_once(text,old,new):
 assert text.count(old)==1,('Benchmark adapter needs review',old)
 return text.replace(old,new)
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ('baseline-archive','work','report'):p.add_argument('--'+n,type=Path,required=True)
 a=p.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True)
 files=[*sorted((ROOT/'native/remastered').glob('*.h')),ROOT/'tests/native_zoom137.cpp',Path(__file__)]
 def binding():return {str(f.relative_to(ROOT)):sha(f)for f in files}
 before=binding()
 with zipfile.ZipFile(a.baseline_archive) as z:baseline=z.read(next(n for n in z.namelist()if n.endswith('/native/remastered/compositor.h')))
 text=(ROOT/'tests/native_zoom137.cpp').read_text()
 text=replace_once(text,'for(int percent:{100,75,50})','for(int percent:{50})')
 text=replace_once(text,'for(int frame=-3;frame<13;++frame)','for(int frame=-8;frame<32;++frame)')
 text=replace_once(text,'if(frame>=0){terrain.push_back(t);','if(frame>=0){std::cout<<"SAMPLE {\\\"padding\\\":"<<pad<<",\\\"lights\\\":"<<(light?"true":"false")<<",\\\"frame\\\":"<<frame<<",\\\"totalMs\\\":"<<all<<"}\\n";terrain.push_back(t);')
 text=replace_once(text,'\\"cases\\":12,\\"samplesPerCase\\":13,\\"warmup\\":3','\\"cases\\":4,\\"samplesPerCase\\":32,\\"warmup\\":8')
 binaries={}
 for mode in ('baseline','candidate'):
  stage=a.work/mode;shutil.copytree(ROOT/'native/remastered',stage/'native/remastered',dirs_exist_ok=True);(stage/'tests').mkdir(exist_ok=True);unit=stage/'tests/native_zoom137.cpp';unit.write_text(text)
  if mode=='baseline':(stage/'native/remastered/compositor.h').write_bytes(baseline)
  exe=a.work/(mode+'.bin');r=subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O2',unit,'-o',exe],capture_output=True,text=True);(a.work/(mode+'.compile.log')).write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr[-6000:]
  binaries[mode]=exe
 cpu=max(os.sched_getaffinity(0)) if hasattr(os,'sched_getaffinity') else None
 def affinity():
  if cpu is not None:os.sched_setaffinity(0,{cpu})
 runs=[]
 for index,mode in enumerate(('baseline','candidate','candidate','baseline')):
  r=subprocess.run([binaries[mode]],capture_output=True,text=True,preexec_fn=affinity if cpu is not None else None,timeout=600);log=a.work/(str(index)+'-'+mode+'.log');log.write_text(r.stdout+r.stderr);assert r.returncode==0,r.stderr[-6000:]
  records=[json.loads(line[5:])for line in r.stdout.splitlines()if line.startswith('CASE ')];samples=[json.loads(line[7:])for line in r.stdout.splitlines()if line.startswith('SAMPLE ')];assert len(records)==4 and len(samples)==128
  runs.append({'variant':mode,'records':records,'samples':samples,'logSha256':sha(log),'binarySha256':sha(binaries[mode])})
 comparisons=[]
 for pad in (0,7):
  for light in (False,True):
   stats={};hashes=[]
   for mode in ('baseline','candidate'):
    selected=[r for r in runs if r['variant']==mode];values=[s['totalMs']for r in selected for s in r['samples']if s['padding']==pad and s['lights']==light]
    medians=[]
    for r in selected:
     row=next(x for x in r['records']if x['padding']==pad and x['lights']==light);medians.append(row['totalMedianMs']);hashes.append(row['rasterSequence'])
    values.sort();stats[mode]={'medianMs':statistics.median(values),'p95Ms':values[int(.95*(len(values)-1))],'minMs':min(values),'maxMs':max(values),'runMedianRangeMs':[min(medians),max(medians)],'samples':len(values)}
   assert len(set(hashes))==1,'Raster sequence changed'
   b=stats['baseline']['medianMs'];c=stats['candidate']['medianMs'];comparisons.append({'padding':pad,'lights':light,'rasterExact':True,'stats':stats,'medianImprovementPercent':100*(b-c)/b,'candidateMedianLower':c<b})
 assert before==binding(),'Production renderer changed during benchmark'
 report={'passed':True,'sourceSha256':before,'baselineArchiveSha256':sha(a.baseline_archive),'baselineCompositorSha256':hashlib.sha256(baseline).hexdigest(),'adapterSourceSha256':hashlib.sha256(text.encode()).hexdigest(),'order':'ABBA','cpuAffinity':cpu,'zoomPercent':50,'warmupsPerCasePerRun':8,'measuredFramesPerCasePerVariant':64,'comparisons':comparisons,'runs':runs,'allCaseMediansImproved':all(x['candidateMedianLower']for x in comparisons),'hardwarePerformanceEvidence':False,'scope':'One bounded ABBA rerun after native builds, pinned to one available host CPU. Identical synthetic2080x960 logical workload, opaque/alpha terrain/sprites/fog, lights on/off and packed/padded rows.32 measured frames after8 warmups for each case/run. Pooled median and raw/range data expose variance. No power/thermal control or handset FPS claim; final native assets and visual correctness are validated separately. Earlier noisy report is retained unchanged.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
 for c in comparisons:print(json.dumps(c))
 print(a.report)
if __name__=='__main__':main()
