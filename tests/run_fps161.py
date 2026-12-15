#!/usr/bin/env python3
"""Exercise actual FPS sampling, options callbacks and successful display hooks."""
from pathlib import Path
import argparse,hashlib,json,subprocess
from run_lobby_ui94 import method

ROOT=Path(__file__).resolve().parents[1]
JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home',type=Path,required=True)
    args=parser.parse_args()
    tracked=[JAVA/(n+'.java')for n in ('FrameRateCounter161','FpsOverlay161','NativeSurface','MainActivity')]
    tracked += [Path(__file__).resolve(),ROOT/'tests/FpsOverlay161Test.java.in',ROOT/'tests/run_lobby_ui94.py']
    before={str(p.relative_to(ROOT)):sha(p)for p in tracked}
    surface=(JAVA/'NativeSurface.java').read_text();activity=(JAVA/'MainActivity.java').read_text()
    out=ROOT/'build-native/fps161';src=out/'src';classes=out/'classes';classes.mkdir(parents=True,exist_ok=True)
    methods='\n'.join(method(surface,n).replace('private ','',1)for n in (
        'setFpsOverlayEnabled161','fpsOverlayVisible161','presentedFrame161','drawFpsOverlay161','drawSurface132'))
    body=(ROOT/'tests/FpsOverlay161Test.java.in').read_text().replace('/* SURFACE_METHODS */',methods).replace(
        '/* ACTIVITY_METHOD */',method(activity,'showFpsOverlay161').replace('private ','',1))
    sources={
      'org/openbw/androidtest/FpsOverlay161Test.java':body,
      'android/content/SharedPreferences.java':'package android.content;public interface SharedPreferences {boolean getBoolean(String k,boolean d);Editor edit();interface Editor{Editor putBoolean(String k,boolean v);void apply();}}',
      'android/graphics/Typeface.java':'package android.graphics;public class Typeface {public static final Typeface MONOSPACE=new Typeface();}',
      'android/graphics/Paint.java':'package android.graphics;public class Paint{public static final int ANTI_ALIAS_FLAG=1;public int color;public float size;public Paint(){}public Paint(int flags){}public void setColor(int c){color=c;}public void setTextSize(float s){size=s;}public void setTypeface(Typeface f){}}',
      'android/graphics/Canvas.java':'package android.graphics;public class Canvas{public int rectangles,texts,rectColor,textColor;public String lastText;public void drawRect(float l,float t,float r,float b,Paint p){rectangles++;rectColor=p.color;if(!(l<r&&t<b))throw new AssertionError("bounds");}public void drawText(String s,float x,float y,Paint p){texts++;lastText=s;textColor=p.color;}public void clear(){rectangles=texts=0;}}'
    }
    for name,text in sources.items():p=src/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(text)
    files=list(src.rglob('*.java'))+[JAVA/'FrameRateCounter161.java',JAVA/'FpsOverlay161.java']
    compile=subprocess.run([args.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*files],capture_output=True,text=True)
    (out/'compile.log').write_text(compile.stdout+compile.stderr);compile.check_returncode()
    run=subprocess.run([args.java_home/'bin/java','-cp',classes,'org.openbw.androidtest.FpsOverlay161Test'],capture_output=True,text=True)
    (out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode()
    summary=json.loads(next(line[7:]for line in run.stdout.splitlines()if line.startswith('RESULT ')))
    # These lifecycle seams are deliberately not replaced by the host adapter.
    assert 'fpsOverlay161.counter.reset();' in method(surface,'resume')
    assert 'fpsOverlay161.counter.reset();' in method(surface,'suspend')
    assert 'fpsOverlay161.counter.reset();' in method(surface,'ensurePresenter132')
    assert 'drawFpsOverlay161(c);' in method(surface,'draw')
    assert '"Show FPS"' in method(surface,'drawPause') if 'private boolean drawPause(' in surface else '"Show FPS"' in surface
    assert 'showFpsOverlay161(panel, settings);' in method(activity,'showRendererSettings')
    assert '.putBoolean(FpsOverlay161.KEY' not in method(surface,'saveSettings'),'Unrelated settings must not overwrite a newly queued FPS choice'
    assert before=={str(p.relative_to(ROOT)):sha(p)for p in tracked},'Sources changed during FPS test'
    report={'passed':summary['passed'],'build':161,'sourceSha256':before,'result':summary,
        'scope':'Actual counter, Canvas overlay, extracted unmodified NativeSurface successful GLES/Canvas presentation paths, render-worker options setter, visibility/layout cache and MainActivity checkbox callback. Tests steady rates1/5/24/30/60/90/120/144, stalls, clock reset, failed/null/duplicate presentation, fallback, modal/context reset, rapid preference toggles, noninteractive geometry across viewport widths.',
        'limits':['Host Android boundary adapters; no physical display latency or phone FPS measurement.','Overlay reports successfully submitted display frames, not simulation speed or hardware scanout timing.']}
    (ROOT/'validation/fps161.json').write_text(json.dumps(report,indent=2)+'\n')

if __name__=='__main__':main()
