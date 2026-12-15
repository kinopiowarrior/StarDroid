#!/usr/bin/env python3
"""Execute exact production focus/cancel methods with bounded host input adapters."""
import argparse, hashlib, importlib.util, json, subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--work',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/placement-lifecycle136.json');a=p.parse_args();a.work.mkdir(parents=True,exist_ok=True)
 spec=importlib.util.spec_from_file_location('extract',ROOT/'tests/run_lobby_ui94.py');extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
 src=ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java';activity=ROOT/'app/src/main/java/org/openbw/androidtest/MainActivity.java';s=src.read_text();methods=['interruptInput136','interruptInputNow136','cancelGesture'];production='\n'.join(extract.method(s,n)for n in methods)
 assert 'interruptInputNow136();' in extract.method(s,'suspend')
 assert 'interruptInput136();' in extract.method(s,'surfaceDestroyed')
 assert 'interruptInputNow136();' in extract.method(s,'touch')
 assert 'interruptInputNow136();' in extract.method(s,'desktopMotion')
 assert 'game.interruptInput136();' in extract.method(activity.read_text(),'resetPhysicalInput')
 assert 'interruptedPlacement136 && activeGame' in extract.method(s,'resizeWorld')
 template=ROOT/'tests/PlacementLifecycle136Harness.java.in';java=a.work/'PlacementLifecycle136Harness.java';java.write_text(template.read_text().replace('/* PRODUCTION_METHODS */',production))
 subprocess.run([a.java_home/'bin/javac','-d',a.work/'classes',java],check=True)
 run=subprocess.run([a.java_home/'bin/java','-cp',a.work/'classes','org.openbw.androidtest.PlacementLifecycle136Harness'],text=True,capture_output=True);(a.work/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode();result=json.loads(next(s[7:]for s in run.stdout.splitlines()if s.startswith('RESULT ')))
 tracked=[Path(__file__),template,ROOT/'tests/run_lobby_ui94.py',src,activity];a.report.parent.mkdir(parents=True,exist_ok=True)
 a.report.write_text(json.dumps({'passed':True,'build':136,'result':result,'sourceSha256':{str(x.relative_to(ROOT)):hashlib.sha256(x.read_bytes()).hexdigest()for x in tracked},'sourceMethodSha256':{str(src.relative_to(ROOT))+':'+n:hashlib.sha256(extract.method(s,n).encode()).hexdigest()for n in methods},'scope':'Exact production interruption and cancellation methods exercised for touch, desktop, gamepad, repeated focus/pause, changed viewport, modal/page/end-game, pending-build completion and explicit cancellation. JNI and Android lifecycle are host adapters; no physical notification-shade claim.'},indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
