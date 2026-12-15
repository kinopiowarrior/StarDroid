#!/usr/bin/env python3
"""Compile production observer setup/statistics and exercise actual phone panel methods."""
from pathlib import Path
import argparse,hashlib,json,subprocess,os
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,required=True);a=p.parse_args()
 out=ROOT/'build-native/observer-ui160';out.mkdir(parents=True,exist_ok=True)
 tracked=[JAVA/(n+'.java')for n in ['MatchSetup','ObserverStats159','MatchOutcome','NativeSurface','NativeHud','NativeBridge','NativeResults']]+[Path(__file__),ROOT/'tests/ObserverUi159Test.java',ROOT/'tests/ObserverRoster160Test.java',ROOT/'tests/ObserverPanel160Harness.java.in',ROOT/'tests/ObserverProduction159Harness.java.in']
 before={str(p.relative_to(ROOT)):sha(p)for p in tracked};results={}
 def run(name,args):
  r=subprocess.run(list(map(str,args)),capture_output=True,text=True,cwd=ROOT);(out/(name+'.log')).write_text(r.stdout+r.stderr)
  if r.returncode:raise RuntimeError(r.stdout+r.stderr)
  for line in r.stdout.splitlines():
   if line.startswith('RESULT '):results[name]=json.loads(line[7:]);print(name,line)
 src=out/'panel-src';classes=out/'panel-classes';classes.mkdir(parents=True,exist_ok=True)
 s=(JAVA/'NativeSurface.java').read_text();methods='\n'.join(method(s,n).replace('private ','',1)for n in ['setObserverRole159','drawCustomPlayers160','openLocalRace159','drawLocalRace159','localObserver159','spectating159','observerView159','openObserverStatistics159','refreshObserverStatistics159','setObserverView159','drawObserverControls159','observerProductionName159','observerPlayerName159','drawObserverStatistics159'])
 sources={'org/openbw/androidtest/ObserverPanel159Harness.java':(ROOT/'tests/ObserverPanel160Harness.java.in').read_text().replace('/* PRODUCTION_METHODS */',methods),
 'android/graphics/RectF.java':'package android.graphics;public class RectF{public float left,top,right,bottom;public RectF(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}}',
 'android/graphics/Rect.java':'package android.graphics;public class Rect{}',
 'android/graphics/Paint.java':'package android.graphics;public class Paint{public void setColor(int c){}}',
 'android/graphics/Canvas.java':'package android.graphics;public class Canvas{public void save(){}public void restore(){}public void clipRect(float l,float t,float r,float b){}public void drawRect(float l,float t,float r,float b,Paint p){}}',
 'android/graphics/Bitmap.java':'package android.graphics;public class Bitmap{public int getWidth(){return 32;}public int getHeight(){return 32;}}'}
 for name,body in sources.items():f=src/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body)
 files=list(src.rglob('*.java'))+[JAVA/(n+'.java')for n in ['ObserverStats159','MatchSetup','MatchOutcome']]+[ROOT/'tests/ObserverUi159Test.java',ROOT/'tests/ObserverRoster160Test.java']
 run('compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-cp',a.json_jar,'-d',classes,*files])
 for name in ['ObserverUi159Test','ObserverRoster160Test','ObserverPanel159Harness']:run(name,[a.java_home/'bin/java','-cp',str(classes)+os.pathsep+str(a.json_jar),'org.openbw.androidtest.'+name])
 hud=(JAVA/'NativeHud.java').read_text();production=out/'production-src';productionClasses=out/'production-classes';productionClasses.mkdir(parents=True,exist_ok=True)
 body=(ROOT/'tests/ObserverProduction159Harness.java.in').read_text().replace('/* PRODUCTION_METHODS */',method(hud,'drawProduction')+'\n'+method(hud.replace('  static int number(', '  public static int number('),'number'))
 productionSources={n:b for n,b in sources.items()if n.startswith('android/')};productionSources['org/openbw/androidtest/ObserverProduction159Harness.java']=body
 for name,body in productionSources.items():f=production/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(body)
 run('production-compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',productionClasses,*production.rglob('*.java')])
 run('ObserverProduction159Harness',[a.java_home/'bin/java','-cp',productionClasses,'org.openbw.androidtest.ObserverProduction159Harness'])
 assert before=={str(p.relative_to(ROOT)):sha(p)for p in tracked},'Sources changed during run'
 report={'passed':all(r['passed']for r in results.values()),'build':160,'sourceSha256':before,'jsonJarSha256':sha(a.json_jar),'results':results,'scope':'Actual setup/copy/save metadata, bounded production snapshot parser, unchanged ordinary and sparse UMS role handling, legacy eight-computer observer saves, new lobbies capped at eight participant rows including Observer, all opponent-controller masks on2/4/8-start maps, reserved closed rows, repeat role changes, map size changes, unchanged combat identities, and extracted unmodified roster/statistics render/actions with host Canvas/JNI boundary adapters. Three phone viewport widths, eight player rows, page limits, owner selection, removed watch action, retained view cycling, 4Hz scans, paused cache, rewind invalidation, corrupt input fallback.','limits':['Not physical Android touch/font/artwork validation.','Statistics values and native command gating are covered by separate native tests.']}
 (ROOT/'validation/observer-ui160.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
