#!/usr/bin/env python3
"""Execute production frame density and pack lifecycle methods on bounded host adapters."""
from pathlib import Path
import argparse, hashlib, json, re, subprocess, tempfile
from run_map_details92 import method, extract_method
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/frame-presentation131.json');a=p.parse_args()
 surface=(SRC/'NativeSurface.java').read_text();pack=(SRC/'RemasteredPack.java').read_text()
 names=['applyHd2Selection','applyInterfaceGraphicsPolicy','allocateWorldBitmap','resizeWorld','parkWorldPointer137','renderCanvas','resume','frontendBounds131','graphicsChangesAllowed133','remasteredGraphics']
 regions={name:method(surface,name) for name in names}
 summary=extract_method(pack,re.search(r'^  static final class Result \{',pack,re.M))
 source=(ROOT/'tests/FramePresentation131Harness.java.in').read_text().replace('/* METHODS */','\n'.join(regions.values())).replace('/* SUMMARY */',summary)
 tracked=[SRC/(name+'.java') for name in ['NativeSurface','Hd2FrameSize','Hd2SpritePack','RemasteredPack','FrontendViewport131']]+[ROOT/'native/runtime.cpp',ROOT/'native/remastered/catalog.h',Path(__file__),ROOT/'tests/FramePresentation131Harness.java.in',ROOT/'tests/run_map_details92.py']
 before={str(f.relative_to(ROOT)):sha(f) for f in tracked}
 native=(ROOT/'native/runtime.cpp').read_text();body=native.split('static void render_world_pixels(',1)[1].split('#include "patch_probe119.h"',1)[0]
 assert body.count('openbw_render(now_ms)')==1 and 'hd2_output_requested = dst != nullptr' in body and 'classic_pitch, doubled ? 2 : 1)' in body and 'hud_visible_rows' in body
 assert 'applyHd2Selection' not in method(surface,'tick') and 'allocateWorldBitmap' not in method(surface,'tick')
 assert 'synchronized (NativeSurface.class)' in surface
 rows=re.findall(r'\{(\d+), (\d+), \d+, \d+, \d+, "main_\d+\.anim"\}',(ROOT/'native/remastered/catalog.h').read_text())
 assert len(rows)==999 and max(int(frames) for _,frames in rows)>1
 with tempfile.TemporaryDirectory(prefix='stardroid-presentation131-') as tmp:
  out=Path(tmp);java=out/'FramePresentation131Harness.java';java.write_text(source)
  subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-d',str(out),str(java),str(SRC/'Hd2SpritePack.java'),str(SRC/'Hd2FrameSize.java'),str(SRC/'FrontendViewport131.java')],check=True)
  result=subprocess.run([str(a.java_home/'bin/java'),'-Xmx128m','-cp',str(out),'org.openbw.androidtest.FramePresentation131Harness',str(out/'pack')],check=True,capture_output=True,text=True);print(result.stdout)
 report=json.loads(result.stdout.strip().removeprefix('RESULT '))
 assert before=={str(f.relative_to(ROOT)):sha(f) for f in tracked},'Presentation sources changed during test'
 report.update(sourceSha256=before,testedRegionSha256={n:hashlib.sha256(code.encode()).hexdigest() for n,code in regions.items()},catalogTypes=len(rows),catalogPoseReferences=sum(int(frames) for _,frames in rows),physicalAndroidTested=False,inputsUnchangedDuringExecution=True,scope='Production NativeSurface selection, resume, density allocation, resize and Canvas-limit methods execute on deterministic host adapters; Hd2SpritePack and Hd2FrameSize are full production classes. Bitmap allocations and JNI are instrumented test adapters. Native pixel compositor, GPU behavior and real out-of-memory pressure are covered separately; this gate does not claim a device reproduction.')
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
