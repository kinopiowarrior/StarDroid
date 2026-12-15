#!/usr/bin/env python3
"""Run exact options methods against deterministic Android widget adapters."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,subprocess
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/graphics-options140.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 files=[SRC/'MainActivity.java',SRC/'NativeSurface.java',Path(__file__),ROOT/'tests/GraphicsOptions140Harness.java.in',ROOT/'tests/run_lobby_ui94.py'];before={str(f.relative_to(ROOT)):sha(f)for f in files}
 spec=importlib.util.spec_from_file_location('methods',ROOT/'tests/run_lobby_ui94.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
 surface=(SRC/'NativeSurface.java').read_text();activity=(SRC/'MainActivity.java').read_text();classic=m.method(surface,'drawClassicMenu');marker='    } else if (modal.equals("video")) {';start=classic.index(marker)+len(marker);video=classic[start:classic.index('    } else if (modal.equals("network")) {',start)]
 body=(ROOT/'tests/GraphicsOptions140Harness.java.in').read_text().replace('/* GAME_METHODS */','\n'.join(m.method(surface,n)for n in ['graphicsChangesAllowed133','switchGraphics','remasteredGraphics'])).replace('/* ACTIVITY_METHODS */','\n'.join(m.method(activity,n)for n in ['graphicsChangesAllowed133','showBattlefieldSprites'])).replace('/* ERROR_METHOD */',m.method(surface,'drawNearbyError139')).replace('/* VIDEO */',video)
 target=out/'GraphicsOptions140Harness.java';target.write_text(body)
 steps=[]
 for args in [[a.java_home/'bin/javac','--release','8','-d',out/'classes',target],[a.java_home/'bin/java','-cp',out/'classes','org.openbw.androidtest.GraphicsOptions140Harness']]:
  r=subprocess.run(list(map(str,args)),capture_output=True,text=True,timeout=90);steps.append({'exitCode':r.returncode,'output':r.stdout+r.stderr});assert r.returncode==0,r.stdout+r.stderr
 result=json.loads(next(x[7:]for x in r.stdout.splitlines()if x.startswith('RESULT ')));assert before=={str(f.relative_to(ROOT)):sha(f)for f in files}
 a.report.write_text(json.dumps({'passed':True,'result':result,'sourceSha256':before,'generatedHarnessSha256':sha(target),'physicalAndroidTested':False,'scope':'Extracted current MainActivity graphics options, Surface graphics switching/EUD guards, Video branch and multiplayer error methods execute against deterministic widget adapters. Installed/missing HD, busy/nonbusy, multiplayer/solo, EUD/non-EUD, radios persistence, local switch dispatch, absent diagnostic controls and retained exact errors. Rendering/cache/simulation behavior covered by separate real-asset/native tests.'},indent=2)+'\n');print(r.stdout)
if __name__=='__main__':main()
