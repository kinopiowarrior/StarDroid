#!/usr/bin/env python3
"""Check production cursor placement, preference persistence and input exclusion."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, os, subprocess

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for key in ['java-home','json-jar','output']:p.add_argument('--'+key,type=Path,required=True)
 p.add_argument('--tested-build',type=int,default=149)
 p.add_argument('--report',type=Path,default=ROOT/'validation/selection-button149.json')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert not out.is_relative_to(ROOT),'Keep generated test files outside source'
 tracked=[SRC/n for n in ['ControlSettings.java','SelectionButtonLayout149.java','NativeSurface.java']]
 tracked += [Path(__file__),ROOT/'tests/SelectionButton149Harness.java.in',ROOT/'tests/run_lobby_ui94.py']
 before={str(x.relative_to(ROOT)):sha(x) for x in tracked}
 spec=importlib.util.spec_from_file_location('surface_methods',ROOT/'tests/run_lobby_ui94.py')
 helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
 surface=(SRC/'NativeSurface.java').read_text()
 names=['selectionButtonRect149','drawSelectionButton','drawCommandModeButton','add','gamepadWorld','syncSelectionOcclusion113']
 methods='\n'.join(helper.method(surface,n) for n in names)
 harness=(ROOT/'tests/SelectionButton149Harness.java.in').read_text().replace('/* METHODS */',methods)
 sources={
 'org/openbw/androidtest/SelectionButton149Harness.java':harness,
 'android/graphics/Canvas.java':'package android.graphics;public final class Canvas{}',
 'android/graphics/RectF.java':'''package android.graphics;public final class RectF{public float left,top,right,bottom;public RectF(float l,float t,float r,float b){set(l,t,r,b);}public void set(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}public float width(){return right-left;}public float height(){return bottom-top;}public boolean contains(float x,float y){return x>=left&&x<right&&y>=top&&y<bottom;}}''',
 'android/content/SharedPreferences.java':'''package android.content;public interface SharedPreferences{String getString(String k,String d);Editor edit();interface Editor{Editor putString(String k,String v);void apply();}}'''}
 files=[]
 for n,body in sources.items():
  f=out/'src'/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body);files.append(f)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,files),str(SRC/'ControlSettings.java'),str(SRC/'SelectionButtonLayout149.java')],check=True)
 run=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.SelectionButton149Harness'],capture_output=True,text=True)
 (out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode()
 result=json.loads(next(x[7:] for x in run.stdout.splitlines() if x.startswith('RESULT ')))
 stable=before=={str(x.relative_to(ROOT)):sha(x) for x in tracked}
 assert stable,'Source changed during test'
 report={'passed':result['passed'] and stable,'testedBuild':a.tested_build,'result':result,'sourceSha256':before,'sourcesUnchangedDuringRun':stable,'physicalAndroidTested':False,
 'scope':'Production layout, ControlSettings JSON persistence, extracted draw/hit registration, gamepad world exclusion and native occlusion routing run on host. Console rectangles model race rims and enlarged command areas; no game artwork or physical camera cutout is emulated. Default geometry, exact one-button lower offset on the same edge, scaled hit areas, zoom, cache invalidation and cleanup verified.'}
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
