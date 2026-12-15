#!/usr/bin/env python3
"""Exercise exact render-thread selection/cache and animation refresh methods."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,subprocess
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/graphics-handoff141.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 files=[SRC/n for n in ['NativeSurface.java','NativeGlue.java','RemasteredStory.java','Hd2SpritePack.java']]+[Path(__file__),ROOT/'tests/GraphicsHandoff141Harness.java.in',ROOT/'tests/run_lobby_ui94.py']
 before={str(f.relative_to(ROOT)):sha(f) for f in files}
 spec=importlib.util.spec_from_file_location('methods',ROOT/'tests/run_lobby_ui94.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
 surface=(SRC/'NativeSurface.java').read_text();body=(ROOT/'tests/GraphicsHandoff141Harness.java.in').read_text().replace('/* SURFACE_METHODS */','\n'.join(m.method(surface,n) for n in ['applyHd2Selection','applyInterfaceGraphicsPolicy','graphicsChangesAllowed133','releaseGraphicsCaches133'])).replace('/* GLUE_REFRESH */',m.method((SRC/'NativeGlue.java').read_text(),'refreshGraphics141')).replace('/* STORY_REFRESH */',m.method((SRC/'RemasteredStory.java').read_text(),'refreshGraphics141'))
 target=out/'GraphicsHandoff141Harness.java';target.write_text(body)
 stub=out/'CarbotPack141.java';stub.write_text('''package org.openbw.androidtest;
import java.io.File;
final class CarbotPack141 {
 static boolean available(File generation){return generation!=null&&new File(generation,"carbot-ready141").isFile()&&new File(generation,"carbot-render141").isDirectory();}
 static File renderDirectory(File generation){return available(generation)?new File(generation,"carbot-render141"):null;}
}
''')
 for args in [[a.java_home/'bin/javac','--release','8','-d',out/'classes',target,stub,SRC/'Hd2SpritePack.java'],[a.java_home/'bin/java','-cp',out/'classes','org.openbw.androidtest.GraphicsHandoff141Harness',out/'fixtures']]:
  r=subprocess.run(list(map(str,args)),capture_output=True,text=True,timeout=90);assert r.returncode==0,r.stdout+r.stderr
 result=json.loads(next(x[7:] for x in r.stdout.splitlines() if x.startswith('RESULT ')));assert before=={str(f.relative_to(ROOT)):sha(f) for f in files},'Source changed during handoff gate'
 a.report.write_text(json.dumps({'passed':True,'result':result,'sourceSha256':before,'generatedHarnessSha256':sha(target),'capabilityAdapterSha256':sha(stub),'physicalAndroidTested':False,'scope':'Exact production NativeSurface applyHd2Selection, applyInterfaceGraphicsPolicy and releaseGraphicsCaches133 methods; NativeGlue and RemasteredStory visual refresh methods; real Hd2SpritePack persistence. Host adapters verify cache invalidation order, selected native/Java roots, Classic movie base root, repeated selection no-op, HUD/portrait/brief/title refresh, menu clocks/layer timing and story reading position retained, EUD interface guard, native-load rejection fallback, stale/absent/failing GPU context cleanup. Asset pixels, actual GL execution, decoder output and physical Android lifecycle are separate checks.'},indent=2)+'\n');print(r.stdout.strip())
if __name__=='__main__':main()
