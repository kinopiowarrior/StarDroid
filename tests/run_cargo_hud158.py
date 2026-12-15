#!/usr/bin/env python3
"""Exercise complete production HUD dispatch and cargo/status rendering on host boundaries."""
from pathlib import Path
import argparse, ast, hashlib, json, subprocess, zipfile
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1]
JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--baseline-source',type=Path,required=True);p.add_argument('--statdata',type=Path,required=True);a=p.parse_args()
 out=ROOT/'build-native/cargo158';out.mkdir(parents=True,exist_ok=True)
 hud=(JAVA/'NativeHud.java').read_text();template=ROOT/'tests/CargoHud158Harness.java.in';adapter=ROOT/'tests/run_production_progress153.py'
 tracked=[JAVA/'NativeHud.java',JAVA/'PortraitLayout134.java',template,adapter,ROOT/'tests/run_lobby_ui94.py',Path(__file__)]
 before={str(f.relative_to(ROOT)):sha(f) for f in tracked}
 tree=ast.parse(adapter.read_text());assignment=next(n for n in ast.walk(tree) if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='graphics'for t in n.targets));graphics=ast.literal_eval(assignment.value)
 graphics['RectF.java']=graphics['RectF.java'].replace('public float width()', 'public boolean contains(float x,float y){return x>=left&&x<right&&y>=top&&y<bottom;}public float width()')
 graphics['Paint.java']='''package android.graphics;public class Paint{public int color=0xffffffff;public void setColor(int c){color=c;}}'''
 graphics['Canvas.java']=graphics['Canvas.java'].replace('public void scale(', 'public void translate(float x,float y){g.translate(x,y);}public void drawRect(float l,float t,float r,float b,Paint p){g.setColor(new java.awt.Color(p.color,true));g.fill(new Rectangle2D.Float(l,t,r-l,b-t));}public void drawText(String s,float x,float y,Paint p){g.setColor(new java.awt.Color(p.color,true));g.setFont(new Font("Monospaced",Font.PLAIN,9));g.drawString(s,x,y+8);}public void scale(')
 with zipfile.ZipFile(a.baseline_source)as z:baseline=z.read(next(n for n in z.namelist()if n.endswith('/NativeHud.java'))).decode()
 results={}
 for label,source in [('before',baseline),('fixed',hud)]:
  directory=out/label;src=directory/'src';classes=directory/'classes';classes.mkdir(parents=True,exist_ok=True)
  methods='\n'.join(method(source.replace('  static int ', '  public static int '),n)for n in ['draw','drawCargo','drawUnitStatus','singleLine137','selectionIconRect125','infoOffset136','informationBounds137','number','healthColor'])
  harness=template.read_text().replace('/* PRODUCTION_METHODS */',methods)
  sources={'android/graphics/'+name:body for name,body in graphics.items()};sources['org/openbw/androidtest/CargoHud158Harness.java']=harness
  for name,body in sources.items():f=src/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body)
  c=subprocess.run([a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*src.rglob('*.java'),JAVA/'PortraitLayout134.java'],capture_output=True,text=True);(directory/'compile.log').write_text(c.stdout+c.stderr)
  if c.returncode:raise RuntimeError(c.stderr)
  r=subprocess.run([a.java_home/'bin/java','-Djava.awt.headless=true','-cp',classes,'org.openbw.androidtest.CargoHud158Harness',str(label=='fixed').lower(),a.statdata.resolve(),directory.resolve()],capture_output=True,text=True);(directory/'run.log').write_text(r.stdout+r.stderr);print(label,r.stdout+r.stderr);r.check_returncode()
  results[label]=json.loads(next(s[7:]for s in r.stdout.splitlines()if s.startswith('RESULT ')))
 assert results['before']['cargoTextViolations']>0 and results['fixed']['cargoTextViolations']==0
 assert before=={n:sha(ROOT/n)for n in before},'Source changed during cargo test'
 report={'passed':True,'testedBuild':158,'results':results,'sourceSha256':before,'baselineSourceSha256':sha(a.baseline_source),'privateStatdataSha256':sha(a.statdata),'renders':[{'file':str(f.relative_to(out)),'sha256':sha(f)}for f in out.rglob('*.png')],
 'scope':'Unmodified complete NativeHud.draw plus production drawCargo, drawUnitStatus, title and selection geometry. JNI/Android/font/portrait/command-resource boundaries are host adapters. Original statdata.bin cargo positions are decoded by a bounded fixture. Covers Dropship, Shuttle, Overlord and Bunker with one/two/four-space cargo, mixed cargo, empty/load/unload transitions, rank/effect/detector/energy text, no/multiple selections and production priority across Classic/HD/Carbot, three viewport widths and compact/expanded consoles. Name and HP/shields remain, cargo identity/hit geometry unchanged, empty-unit status remains.',
 'limits':['Recorded font labels and AWT fixture raster, not native game art or Android screenshot validation.','Production/detail rendering are dispatch boundaries; existing detail-row raster regression is run separately.','No physical phone or full multiplayer/gameplay claim.']}
 (ROOT/'validation/cargo-hud158.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
