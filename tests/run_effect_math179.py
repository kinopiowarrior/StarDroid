#!/usr/bin/env python3
"""Pixel-exact effect contract against owned textures, with old-code negative control."""
import argparse,hashlib,json,subprocess,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--generation',type=Path,required=True);p.add_argument('--baseline',type=Path,required=True);p.add_argument('--carbot',type=Path);a=p.parse_args()
 out=ROOT/'build-native/effect-math179';out.mkdir(parents=True,exist_ok=True)
 files=[ROOT/'tests/native_effect_math179.cpp',Path(__file__),ROOT/'scripts/prepare_native.py',ROOT/'patches/native-hd-effects179.patch',ROOT/'native/gpu_renderer.cpp']
 files+=sorted((ROOT/'native/remastered').glob('*.h'));files+=[ROOT/'native/classic_gpu169.h',ROOT/'native/diagnostics159.h',ROOT/'native-engine/ui/ui.h']
 before={str(f.relative_to(ROOT)):sha(f)for f in files}
 assets={name:sha(a.generation/name)for name in ['main_171.anim','main_179.anim','main_189.anim','main_210.anim']}
 if a.carbot: assets.update({'carbot/'+name:sha(a.carbot/name)for name in ['main_171.anim','main_179.anim','main_189.anim','main_210.anim']})
 def run(label,cmd,expected=0):
  r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=180);(out/(label+'.log')).write_text(r.stdout+r.stderr)
  if (r.returncode==0)!=(expected==0):raise RuntimeError(label+': '+r.stdout+r.stderr)
  return r
 run('compile',['g++','-std=c++17','-O2','-DSTARDROID_EFFECTS179',ROOT/'tests/native_effect_math179.cpp','-o',out/'current'])
 result=run('current',[out/'current',a.generation]+([a.carbot]if a.carbot else []));print(result.stdout)
 # Same oracle and inputs against immutable pre-fix renderer headers.
 old=(ROOT/'tests/native_effect_math179.cpp').read_text().replace('#include "../native/remastered/compositor.h"','#include "'+str(a.baseline.resolve()/'native/remastered/compositor.h')+'"')
 (out/'baseline.cpp').write_text(old);run('compile-baseline',['g++','-std=c++17','-O2',out/'baseline.cpp','-o',out/'baseline'])
 negative=run('baseline',[out/'baseline',a.generation],expected=1)
 assert 'mapped RGB/alpha/crop oracle mismatch' in negative.stderr
 # Specifically catch the first candidate's trimmed-top-left UV regression.
 top_left=(ROOT/'native/remastered/compositor.h').read_text()
 for header in ['gpu_scene.h','indexed_fallback165.h']:
  top_left=top_left.replace('#include "'+header+'"','#include "'+str(ROOT/'native/remastered'/header)+'"')
 top_left=top_left.replace('int64_t(dx)-int64_t(cx)*2-map.left','int64_t(dx)-left').replace('int64_t(dy)-int64_t(cy)*2-map.top','int64_t(dy)-top')
 (out/'top-left-compositor.h').write_text(top_left)
 top_left_test=(ROOT/'tests/native_effect_math179.cpp').read_text().replace('#include "../native/remastered/compositor.h"','#include "'+str(out/'top-left-compositor.h')+'"')
 (out/'top-left.cpp').write_text(top_left_test)
 run('compile-top-left',['g++','-std=c++17','-O2','-DSTARDROID_EFFECTS179',out/'top-left.cpp','-o',out/'top-left'])
 top_left_negative=run('top-left',[out/'top-left',a.generation]+([a.carbot]if a.carbot else []),expected=1)
 assert 'mapped RGB/alpha/crop oracle mismatch' in top_left_negative.stderr
 stable=before=={str(f.relative_to(ROOT)):sha(f)for f in files};assert stable
 report={'passed':True,'build':179,'sourceSha256':before,'sourceUnchangedDuringRun':stable,'results':json.loads(next(x[7:]for x in result.stdout.splitlines()if x.startswith('RESULT '))),'ownedAssetSha256':assets,'baselineNegativeControl':{'failedAsExpected':True,'reason':negative.stderr.strip(),'rendererSha256':sha(a.baseline/'native/remastered/compositor.h')},'topLeftUvNegativeControl':{'failedAsExpected':True,'reason':top_left_negative.stderr.strip()},'physicalDeviceTested':False,'scope':'Actual owned building masks and all21warp texture phases through production CPU compositor vs independent per-pixel RGB/alpha oracle; common authored image-anchor mapping with independent body/map crop, clips, flips, missing/empty map, global-phase invariance, synthetic partial alpha, all256 white opacity values, stable actual map geometry and optional Carbot mapped textures. GPU/liveimage dispatch covered by separate effect gate.','limits':['No physical Android capture.','Recovered vertex shader passes host UVs through; host UV setup is unavailable. Mapping uses authored common image anchor and unchanged physical texel scale, not asserted retail host equivalence.','White fade intensity is supplied by the original light-table envelope; exact proprietary host multiplyColor is not asserted.']}
 (ROOT/'validation/final-effect-math192.json').write_text(json.dumps(report,indent=2)+'\n')
 print('Negative baseline failed as expected')
if __name__=='__main__':main()
