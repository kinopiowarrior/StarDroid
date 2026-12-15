#!/usr/bin/env python3
"""Execute current movie and Surface lifecycle routing with recorded boundaries."""
from pathlib import Path
import argparse,ast,hashlib,json,re,subprocess
ROOT=Path(__file__).resolve().parents[1];JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def method(p,pattern):
 text=p.read_text();start=re.search(pattern,text,re.M).start();end=text.index('{',start)+1;depth=1
 while depth:depth+=(text[end]=='{')-(text[end]=='}');end+=1
 return text[start:end]
def adapters_from(p):
 tree=ast.parse(p.read_text())
 node=next(n.value for n in ast.walk(tree)if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='adapters'for t in n.targets))
 return{k.value:v.value for k,v in zip(node.keys,node.values)if isinstance(k,ast.Constant)and isinstance(v,ast.Constant)and isinstance(v.value,str)}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/cinematic-surface-audit144.json');a=p.parse_args()
 out=a.output.resolve();assert not out.is_relative_to(ROOT);src=out/'src';classes=out/'classes';classes.mkdir(parents=True,exist_ok=True)
 helper=ROOT/'tests/run_cinematic_audio_audit144.py';graphics=ROOT/'tests/run_portrait_routing144.py';template=ROOT/'tests/CinematicSurfaceAudit144Harness.java.in'
 files=[JAVA/n for n in ['NativeArt.java','NativeSurface.java','MainActivity.java','CinematicAudio144.java']]+[helper,graphics,template,Path(__file__)]
 before={str(f.relative_to(ROOT)):sha(f)for f in files}
 movie=method(JAVA/'NativeArt.java',r'^  static final class Movie ')
 names=['syncAudio','closeCinematic144','finishCinematic','playCinematic','refreshCascCinematics144','suspend','resume','error','showMain','checkDataMove','surfaceDestroyed']
 surface='\n'.join(method(JAVA/'NativeSurface.java',r'^  (?:private |public )?(?:void|boolean) '+n+r'\(')for n in names)
 test=template.read_text().replace('@@MOVIE@@',movie).replace('@@SURFACE@@',surface).replace('@@STOP_GAME@@',method(JAVA/'MainActivity.java',r'^  private void stopGame\('))
 adapters=adapters_from(helper);adapters.update({k:v for k,v in adapters_from(graphics).items()if k.startswith('android/graphics/')})
 adapters['android/util/Log.java']='package android.util;public class Log{public static int e(String a,String b,Throwable t){return 0;}public static int w(String a,String b,Throwable t){return 0;}}'
 adapters['android/view/SurfaceHolder.java']='package android.view;public interface SurfaceHolder{}'
 adapters['org/openbw/androidtest/CinematicSurfaceAudit144Test.java']=test
 for n,b in adapters.items():f=src/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(b+'\n')
 steps=[];passed=True
 for n,cmd in [('compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*sorted(src.rglob('*.java')),JAVA/'CinematicAudio144.java']),('audit',[a.java_home/'bin/java','-cp',classes,'org.openbw.androidtest.CinematicSurfaceAudit144Test'])]:
  r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=60);log=out/(n+'.log');log.write_text(r.stdout+r.stderr);print(r.stdout+r.stderr,end='');steps.append(dict(name=n,exitCode=r.returncode,result=r.stdout.strip(),logSha256=sha(log)))
  if r.returncode:passed=False;break
 stable=before=={n:sha(ROOT/n)for n in before}
 result=dict(passed=passed and stable,testedBuild=144,sourceSha256=before,sourcesUnchangedDuringRun=stable,steps=steps,adapterSha256={n:sha(src/n)for n in adapters},physicalAndroidTested=False,
 scope='Independent verbatim full NativeArt.Movie, selected complete NativeSurface lifecycle methods, actual MainActivity.stopGame and production CinematicAudio144. Recorded JNI/WebM/media/filesystem boundaries verify route, clock, pause, cleanup and once-only continuation.',
 limits=['Platform audio, codec, filesystem import and GPU calls are controlled adapters; no actual game movie, device rendering or timing claim.','The existing tick/draw loop and app-options View hierarchy are not executed; extracted methods execute their real routing statements.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(result,indent=2)+'\n');return 0 if result['passed']else 1
if __name__=='__main__':raise SystemExit(main())
