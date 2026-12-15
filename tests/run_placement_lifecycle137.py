#!/usr/bin/env python3
"""Execute whole production touch/reset/resize routing through interrupted event streams."""
import argparse,hashlib,importlib.util,json,subprocess,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
METHODS=['physicalScale','lx','ly','onTouchEvent','touch','interruptInput136','interruptInputNow136','parkWorldPointer137','cancelGesture',
 'resetDesktop','resetGamepadDrag','resetGamepad','resizeWorld','aim','cameraBottom','placementButtonAt','blockPlacementTouch',
 'blockWorldTouch113','placeBuilding','drawPlacementButtons','drawControls']
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--tested-build',type=int,default=137);p.add_argument('--work',type=Path,required=True);p.add_argument('--baseline-zip',type=Path);p.add_argument('--report',type=Path,default=ROOT/'validation/placement-lifecycle137.json');a=p.parse_args();a.work.mkdir(parents=True,exist_ok=True)
 spec=importlib.util.spec_from_file_location('extract',ROOT/'tests/run_lobby_ui94.py');e=importlib.util.module_from_spec(spec);spec.loader.exec_module(e)
 src=ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java';act=ROOT/'app/src/main/java/org/openbw/androidtest/MainActivity.java';s=src.read_text()
 methods={n:e.method(s,n)for n in METHODS}
 routes={
  'pause': 'interruptInputNow136();' in e.method(s,'suspend'),
  'surfaceDestroyed':'interruptInput136();' in e.method(s,'surfaceDestroyed'),
  'desktopCancel':'interruptInputNow136();' in e.method(s,'desktopMotion'),
  'focusLoss':'resetPhysicalInput();' in e.method(act.read_text(),'onWindowFocusChanged'),
  'physicalReset':'game.interruptInput136();' in e.method(act.read_text(),'resetPhysicalInput'),
  'desktopParking':'parkWorldPointer137();' in e.method(s,'desktopCursor'),
  'gamepadParking':'parkWorldPointer137();' in e.method(s,'advanceGamepad')}
 assert all(routes.values()),routes
 template=ROOT/'tests/PlacementLifecycle137Harness.java.in'
 baseline=None
 if a.baseline_zip:
  with zipfile.ZipFile(a.baseline_zip)as z:old=z.read(next(n for n in z.namelist()if n.endswith('/app/src/main/java/org/openbw/androidtest/NativeSurface.java'))).decode()
  old_methods={n:e.method(old,n)if n!='parkWorldPointer137'else methods[n]for n in METHODS}
  b=a.work/'baseline';b.mkdir(exist_ok=True);j=b/'PlacementLifecycle137Harness.java';j.write_text(template.read_text().replace('/* PRODUCTION_METHODS */','\n'.join(old_methods.values())))
  c=subprocess.run([a.java_home/'bin/javac','-d',b/'classes',j],text=True,capture_output=True);(b/'compile.log').write_text(c.stdout+c.stderr)
  if c.returncode:raise RuntimeError(c.stderr)
  r=subprocess.run([a.java_home/'bin/java','-cp',b/'classes','org.openbw.androidtest.PlacementLifecycle137Harness'],text=True,capture_output=True);(b/'run.log').write_text(r.stdout+r.stderr)
  assert r.returncode!=0 and 'focus then orphan UP pointer=-100,-100' in r.stderr,r.stdout+r.stderr
  baseline={'sourceSha256':hashlib.sha256(old.encode()).hexdigest(),'failedAsExpected':True,'failure':'focus then orphan UP pointer=-100,-100','note':'New parking helper supplied only to compile shared harness; no baseline production path calls it before the reproduced failure.'}
 java=a.work/'PlacementLifecycle137Harness.java';java.write_text(template.read_text().replace('/* PRODUCTION_METHODS */','\n'.join(methods.values())))
 r=subprocess.run([a.java_home/'bin/javac','-d',a.work/'classes',java],text=True,capture_output=True);(a.work/'compile.log').write_text(r.stdout+r.stderr)
 if r.returncode:raise RuntimeError(r.stderr)
 r=subprocess.run([a.java_home/'bin/java','-cp',a.work/'classes','org.openbw.androidtest.PlacementLifecycle137Harness',a.work/'native-trace.txt'],text=True,capture_output=True);(a.work/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr);r.check_returncode()
 result=json.loads(next(line[7:]for line in r.stdout.splitlines()if line.startswith('RESULT ')))
 tracked=[Path(__file__),template,ROOT/'tests/run_lobby_ui94.py'];a.report.parent.mkdir(parents=True,exist_ok=True)
 a.report.write_text(json.dumps({'passed':True,'build':a.tested_build,'result':result,'routes':routes,'baseline':baseline,'nativeTraceSha256':hashlib.sha256((a.work/'native-trace.txt').read_bytes()).hexdigest(),
  'sourceSha256':{str(x.relative_to(ROOT)):hashlib.sha256(x.read_bytes()).hexdigest()for x in tracked},
  'sourceMethodSha256':{str(src.relative_to(ROOT))+':'+n:hashlib.sha256(m.encode()).hexdigest()for n,m in methods.items()},
  'scope':'Complete unmodified production touch entry/router, reset, resize, placement button and Controls menu methods. Queued JNI adapter exercises orphan UP after focus/CANCEL, confirmation presses, repeated overlays, resumed movement, explicit build/cancel, changed viewport and input sources. No physical Android overlay or rendering claim.'},indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
