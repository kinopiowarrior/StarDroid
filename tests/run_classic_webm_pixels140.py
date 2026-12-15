#!/usr/bin/env python3
"""Compare actual original CASC movies to independent FFmpeg planes."""
from pathlib import Path
import argparse,hashlib,json,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['assets','vpx-include','vpx-library','output']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/classic-webm-pixels140.json');a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
 source=a.assets/'classic-webm';selected=sorted((source/'glue').rglob('*.webm'))
 for race in ['tmarine','pzealot','zhydra']:
  for kind in ['fid00','tlk00']:
   matches=list((source/'portrait'/race).glob('*'+kind+'.webm'));assert len(matches)==1;selected+=matches
 fixture=a.output/'fixture'
 for path in selected:
  link=fixture/'HD2'/path.relative_to(source);link.parent.mkdir(parents=True,exist_ok=True)
  if not link.exists():link.symlink_to(path.resolve())
 command=[sys.executable,str(ROOT/'tests/run_hd2_webm.py'),'--assets',str(fixture),'--vpx-include',str(a.vpx_include),'--vpx-library',str(a.vpx_library),'--output',str(a.output/'decode'),'--report',str(a.report)]
 r=subprocess.run(command,text=True,capture_output=True,timeout=600);(a.output/'run.log').write_text(r.stdout+r.stderr);assert r.returncode==0,(r.stdout+r.stderr)[-4000:]
 report=json.loads(a.report.read_text());report['testedBuild']=140;report['assetSha256']={str(f.relative_to(a.assets)):sha(f)for f in selected};report['sourceSha256'][str(Path(__file__).relative_to(ROOT))]=sha(Path(__file__));report['scope']='Actual original SD WebM clips: every menu animation and idle/talking portraits for Terran Marine, Protoss Zealot, Zerg Hydralisk. Production pinned decoder compared to FFmpeg YUV/alpha planes at first/middle/final frames plus backward seek. Original files are privately linked into the retained codec harness; no HD imagery is used.';a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:v for k,v in report.items()if k not in ['sourceSha256','assetSha256','limits','scope']}))
if __name__=='__main__':main()
