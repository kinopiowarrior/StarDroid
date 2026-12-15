#!/usr/bin/env python3
"""Count actual terrain block lookups in private instrumented renderer copies."""
import argparse,hashlib,json,os,shutil,subprocess,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ('baseline-archive','work','report'):p.add_argument('--'+n,type=Path,required=True)
 a=p.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True)
 files=[*sorted((ROOT/'native/remastered').glob('*.h')),ROOT/'tests/native_terrain_work137.cpp',Path(__file__)]
 def binding():return {str(f.relative_to(ROOT)):sha(f)for f in files}
 before=binding()
 with zipfile.ZipFile(a.baseline_archive) as z:baseline=z.read(next(n for n in z.namelist()if n.endswith('/native/remastered/compositor.h'))).decode()
 runs={}
 for mode in ('baseline','candidate'):
  stage=a.work/mode;shutil.copytree(ROOT/'native/remastered',stage/'native/remastered',dirs_exist_ok=True);(stage/'tests').mkdir(exist_ok=True);shutil.copy2(ROOT/'tests/native_terrain_work137.cpp',stage/'tests/native_terrain_work137.cpp')
  header=stage/'native/remastered/compositor.h';text=baseline if mode=='baseline' else header.read_text()
  signature='Quad& acquire(size_t offset, const uint8_t* background) {' if mode=='baseline' else 'Block& acquire_block(size_t key) {'
  assert text.count(signature)==1,'Counter adapter needs review'
  header.write_text(text.replace(signature,signature+' ++terrain_block_lookups137;'))
  exe=a.work/(mode+'.bin');build=subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O2',stage/'tests/native_terrain_work137.cpp','-o',exe],capture_output=True,text=True);(a.work/(mode+'.compile.log')).write_text(build.stdout+build.stderr);assert build.returncode==0,build.stderr[-6000:]
  result=subprocess.run([exe],capture_output=True,text=True);log=a.work/(mode+'.log');log.write_text(result.stdout+result.stderr);assert result.returncode==0,result.stderr
  records=[json.loads(line[5:])for line in result.stdout.splitlines()if line.startswith('CASE ')];assert len(records)==4
  runs[mode]={'records':records,'instrumentedHeaderSha256':sha(header),'binarySha256':sha(exe),'logSha256':sha(log)}
 comparisons=[]
 for b,c in zip(runs['baseline']['records'],runs['candidate']['records']):
  for key in ('zoomPercent','padding','rasterHash'):assert b[key]==c[key],(key,b,c)
  assert c['blockLookups']<b['blockLookups']
  comparisons.append({'zoomPercent':b['zoomPercent'],'padding':b['padding'],'beforeBlockLookups':b['blockLookups'],'afterBlockLookups':c['blockLookups'],'rasterExact':True})
 assert before==binding(),'Source changed during count'
 report={'passed':True,'sourceSha256':before,'baselineArchiveSha256':sha(a.baseline_archive),'baselineCompositorSha256':hashlib.sha256(baseline.encode()).hexdigest(),'comparisons':comparisons,'runs':runs,'hardwarePerformanceEvidence':False,'scope':'One counter is injected into each private production block-lookup method. Identical terrain workload at100/50% zoom with packed/padded rows. Exact output bytes accompany fewer executed block lookups. No timing is collected from instrumented binaries; these counts are work-reduction evidence, not CPU cycles or handset FPS.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
