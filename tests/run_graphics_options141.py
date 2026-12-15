#!/usr/bin/env python3
"""Exercise real graphics selection persistence and exact App Options callbacks.

Android widgets and Carbot capability are deterministic host adapters. The actual
Carbot import/marker validation and renderer are exercised by separate gates.
"""
from pathlib import Path
import argparse, hashlib, importlib.util, json, subprocess
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--java-home',type=Path,required=True)
 p.add_argument('--output',type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/graphics-options141.json')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert not out.is_relative_to(ROOT),'Host outputs must remain outside release source'
 files=[SRC/'MainActivity.java',SRC/'NativeSurface.java',SRC/'Hd2SpritePack.java',Path(__file__),ROOT/'tests/GraphicsOptions141Harness.java.in',ROOT/'tests/run_lobby_ui94.py']
 before={str(f.relative_to(ROOT)):sha(f) for f in files}
 spec=importlib.util.spec_from_file_location('method_extractor',ROOT/'tests/run_lobby_ui94.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
 surface=(SRC/'NativeSurface.java').read_text();activity=(SRC/'MainActivity.java').read_text()
 classic=m.method(surface,'drawClassicMenu');marker='    } else if (modal.equals("video")) {'
 start=classic.index(marker)+len(marker);video=classic[start:classic.index('    } else if (modal.equals("network")) {',start)]
 body=(ROOT/'tests/GraphicsOptions141Harness.java.in').read_text().replace('/* GAME_METHODS */','\n'.join(m.method(surface,n) for n in ['graphicsChangesAllowed133','switchGraphics','remasteredGraphics'])).replace('/* ACTIVITY_METHODS */','\n'.join(m.method(activity,n) for n in ['graphicsChangesAllowed133','showBattlefieldSprites'])).replace('/* ERROR_METHOD */',m.method(surface,'drawNearbyError139')).replace('/* VIDEO */',video)
 target=out/'GraphicsOptions141Harness.java';target.write_text(body)
 stub=out/'CarbotPack141.java';stub.write_text('''package org.openbw.androidtest;
import java.io.File;
final class CarbotPack141 {
 static boolean available(File generation){return generation!=null&&new File(generation,"carbot-ready141").isFile()&&new File(generation,"carbot-render141").isDirectory();}
 static File renderDirectory(File generation){return available(generation)?new File(generation,"carbot-render141"):null;}
}
''')
 steps=[]
 for args in [[a.java_home/'bin/javac','--release','8','-d',out/'classes',target,stub,SRC/'Hd2SpritePack.java'],[a.java_home/'bin/java','-cp',out/'classes','org.openbw.androidtest.GraphicsOptions141Harness',out/'fixtures']]:
  r=subprocess.run(list(map(str,args)),capture_output=True,text=True,timeout=90)
  steps.append({'exitCode':r.returncode,'output':r.stdout+r.stderr});assert r.returncode==0,r.stdout+r.stderr
 result=json.loads(next(x[7:] for x in r.stdout.splitlines() if x.startswith('RESULT ')))
 assert before=={str(f.relative_to(ROOT)):sha(f) for f in files},'Source changed during gate'
 report={'passed':True,'result':result,'sourceSha256':before,'generatedHarnessSha256':sha(target),'capabilityAdapterSha256':sha(stub),'physicalAndroidTested':False,'scope':'Production Hd2SpritePack class and exact current MainActivity graphics options, Surface SD/HD switching/EUD guards, Video branch and multiplayer error methods execute with deterministic host widget/capability adapters. Covers conditional radio presence, independent HD style choice, busy/multiplayer guards, stale capability, persisted two/three-line pointers, old-generation rollback, missing/corrupt pointer and failed atomic-write behavior. Actual Carbot marker/assets/rendering are covered separately.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(r.stdout.strip())
if __name__=='__main__':main()
