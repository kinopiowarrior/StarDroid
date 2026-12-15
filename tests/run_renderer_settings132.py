#!/usr/bin/env python3
"""Execute the production renderer preference and App Options radio handlers."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, subprocess

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--java-home',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--report',type=Path,default=ROOT/'validation/renderer-settings132.json')
    args=parser.parse_args();out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    assert not out.is_relative_to(ROOT),'Keep generated test classes outside the source package'
    spec=importlib.util.spec_from_file_location('extract',ROOT/'tests/run_lobby_ui94.py')
    extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
    activity=(SRC/'MainActivity.java').read_text()
    adapters=json.loads((ROOT/'tests/graphics_controls131_adapters.json').read_text())
    sources={name:body for name,body in adapters.items() if name.startswith('android/widget/') or name=='android/content/res/ColorStateList.java'}
    sources['android/widget/LinearLayout.java']='''package android.widget;public class LinearLayout{public static final int HORIZONTAL=0;public final java.util.List<Object>children=new java.util.ArrayList<>();public final java.util.List<LayoutParams>params=new java.util.ArrayList<>();public void addView(Object child){children.add(child);}public void addView(Object child,LayoutParams p){children.add(child);params.add(p);}public static class LayoutParams{public final int width,height;public final float weight;public LayoutParams(int w,int h,float p){width=w;height=h;weight=p;}}}'''
    sources['android/content/SharedPreferences.java']='''package android.content;public interface SharedPreferences{int getInt(String key,int fallback);Editor edit();interface Editor{Editor putInt(String key,int value);void apply();}}'''
    sources['android/widget/Toast.java']='''package android.widget;public class Toast{public static final int LENGTH_LONG=1;public static String last="";private final String text;private Toast(String text){this.text=text;}public static Toast makeText(Object ctx,String text,int duration){return new Toast(text);}public void show(){last=text;}}'''
    methods='\n'.join(extract.method(activity,name) for name in ['showRendererSettings','rendererUnavailable'])
    template=ROOT/'tests/RendererSettings132Harness.java.in'
    sources['org/openbw/androidtest/RendererSettings132Harness.java']=template.read_text().replace('/* PRODUCTION_ACTIVITY_METHODS */',methods)
    tracked=[SRC/'RendererSettings.java',SRC/'MainActivity.java',Path(__file__),template,ROOT/'tests/graphics_controls131_adapters.json',ROOT/'tests/run_lobby_ui94.py']
    before={str(path.relative_to(ROOT)):sha(path) for path in tracked}
    files=[]
    for name,body in sources.items():
        path=out/'src'/name;path.parent.mkdir(parents=True,exist_ok=True);path.write_text(body);files.append(path)
    subprocess.run([str(args.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-d',str(out/'classes'),*map(str,files),str(SRC/'RendererSettings.java')],check=True)
    result=subprocess.run([str(args.java_home/'bin/java'),'-cp',str(out/'classes'),'org.openbw.androidtest.RendererSettings132Harness'],capture_output=True,text=True)
    (out/'run.log').write_text(result.stdout+result.stderr);print(result.stdout+result.stderr);result.check_returncode()
    record=json.loads(next(line[7:] for line in result.stdout.splitlines() if line.startswith('RESULT ')))
    assert before=={str(path.relative_to(ROOT)):sha(path) for path in tracked},'Production sources changed during verification'
    report={**record,'sourceSha256':before,'physicalAndroidTested':False,'scope':'Production RendererSettings and extracted MainActivity radio/fallback methods run with host SharedPreferences and Android widget adapters. Checks CPU default, malformed preference recovery, roundtrip, mutually exclusive controls, shared state, busy controls, unchanged graphics settings, and visible fallback. Native renderer capability and device layout are tested separately.'}
    args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps(report,indent=2)+'\n')

if __name__=='__main__':main()
