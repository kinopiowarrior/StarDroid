#!/usr/bin/env python3
"""Render imported cursor assets and execute production cargo hit resolution."""
from pathlib import Path
import argparse,hashlib,json,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['classic-data','generation','java-home','json-jar','output','extractor']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/graphics-controls140.json')
 p.add_argument('--reuse-assets',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 for slot,name in enumerate(['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']):
  dest=out/'classic'/str(slot)/'cursor/arrow.grp';dest.parent.mkdir(parents=True,exist_ok=True)
  r=subprocess.run([str(a.extractor),str(a.classic_data/name),'cursor/arrow.grp',str(dest)],capture_output=True)
  if r.returncode:dest.unlink(missing_ok=True)
 cmd=[sys.executable,str(ROOT/'tests/run_hud_visual140.py'),'--harness',str(ROOT/'tests/GraphicsControls140Harness.java.in'),'--tested-build','140','--respect-paint-antialias','--report',str(a.report)]
 for n in ['classic-data','generation','java-home','json-jar','output','extractor']:cmd+=['--'+n,str(getattr(a,n.replace('-','_')))]
 if a.reuse_assets:cmd+=['--reuse-assets']
 subprocess.run(cmd,check=True)
 d=json.loads(a.report.read_text());d['sourceSha256'][str(Path(__file__).relative_to(ROOT))]=hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
 d['scope']='Full production NativeHud/NativeArt/RemasteredArt against imported Classic GRP and Remastered DDS cursor assets. 12 size/armed/mode cases; visible-pixel centering, aspect, original pixel identity, Classic nearest sampling independent of smoothing, owned/shared cursor disposal, actual retail cargo slot positions and overlap hit precedence. Host AWT drawing; no physical Android claim.'
 a.report.write_text(json.dumps(d,indent=2)+'\n')
if __name__=='__main__':main()
