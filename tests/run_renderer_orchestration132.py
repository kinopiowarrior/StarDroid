#!/usr/bin/env python3
"""Run production NativeSurface renderer dispatch against deterministic adapters."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, subprocess

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--java-home',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--report',type=Path,default=ROOT/'validation/renderer-orchestration132.json')
    args=parser.parse_args();out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    assert not out.is_relative_to(ROOT),'Keep generated test classes outside the source package'
    spec=importlib.util.spec_from_file_location('extract',ROOT/'tests/run_lobby_ui94.py')
    extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
    surface=(SRC/'NativeSurface.java').read_text()
    methods=['rendererSettingsChanged','setRendererMode','rendererFailure132','renderWorld132','gpuWorldVisible132','closePresenter132','ensurePresenter132','openPresenter205','drawSurface132','surfaceCreated','surfaceDestroyed']
    production='\n'.join(extract.method(surface,name) for name in methods)
    assert 'private int rendererMode = RendererSettings.CPU;' in surface
    assert 'rendererMode = RendererSettings.read(prefs);' in surface
    assert 'NativeBridge.frame(' not in surface.replace(extract.method(surface,'renderWorld132'),'') ,'A frame call bypasses renderer dispatch'
    template=ROOT/'tests/RendererOrchestration132Harness.java.in'
    sources={
      'android/content/SharedPreferences.java':'package android.content;public interface SharedPreferences{int getInt(String key,int fallback);Editor edit();interface Editor{Editor putInt(String key,int value);void apply();}}',
      'android/graphics/Bitmap.java':'package android.graphics;public class Bitmap{}',
      'android/graphics/Canvas.java':'package android.graphics;public class Canvas{}',
      'android/view/Surface.java':'package android.view;public class Surface{}',
      'android/view/SurfaceHolder.java':'package android.view;import android.graphics.Canvas;public class SurfaceHolder{public int locks,posts;public boolean nullCanvas;public Surface getSurface(){return new Surface();}public Canvas lockHardwareCanvas(){locks++;return nullCanvas?null:new Canvas();}public void unlockCanvasAndPost(Canvas canvas){posts++;}}',
      'org/openbw/androidtest/RendererOrchestration132Harness.java':template.read_text().replace('/* PRODUCTION_RENDERER_METHODS */',production),
    }
    tracked=[SRC/'RendererSettings.java',SRC/'NativeSurface.java',Path(__file__),template,ROOT/'tests/run_lobby_ui94.py']
    before={str(path.relative_to(ROOT)):sha(path) for path in tracked}
    files=[]
    for name,body in sources.items():
        path=out/'src'/name;path.parent.mkdir(parents=True,exist_ok=True);path.write_text(body);files.append(path)
    subprocess.run([str(args.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-d',str(out/'classes'),*map(str,files),str(SRC/'RendererSettings.java')],check=True)
    result=subprocess.run([str(args.java_home/'bin/java'),'-cp',str(out/'classes'),'org.openbw.androidtest.RendererOrchestration132Harness'],capture_output=True,text=True)
    (out/'run.log').write_text(result.stdout+result.stderr);print(result.stdout+result.stderr);result.check_returncode()
    record=json.loads(next(line[7:] for line in result.stdout.splitlines() if line.startswith('RESULT ')))
    assert before=={str(path.relative_to(ROOT)):sha(path) for path in tracked},'Production sources changed during verification'
    report={**record,'sourceSha256':before,'physicalAndroidTested':False,'scope':'Extracted production NativeSurface renderer dispatch, selection, queued preference update, failure notification, presenter lifecycle and Surface callbacks execute with deterministic renderer/native adapters. Checks step accounting on success/fallback/simulation exceptions, Surface epoch gating and delayed destruction, CPU default, retained preference across normal teardown, synchronized permanent fallback, display failures without duplicate animation advance, UI-error propagation, and isolated graphics style. Real EGL/native pixels and physical Android Surface behavior are separate tests.'}
    args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps(report,indent=2)+'\n')

if __name__=='__main__':main()
