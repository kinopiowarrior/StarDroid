#!/usr/bin/env python3
"""EUD map keyboard metadata, recorded input actions, Android compile and original-art popup."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,shutil,subprocess,sys
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--baseline94',type=Path,required=True);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--android-jar',type=Path,required=True);p.add_argument('--audit-dir',type=Path,default=ROOT/'build-native/eud95-audit');p.add_argument('--skip-native',action='store_true');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-input95.json');a=p.parse_args()
OUT=ROOT/'build-native/eud-input95';OUT.mkdir(parents=True,exist_ok=True);results=[]
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def run(name,cmd,timeout=240):
 exe=Path(str(cmd[0]));
 if exe.is_file():exe.chmod(exe.stat().st_mode|0o111)
 r=subprocess.run(list(map(str,cmd)),cwd=ROOT,capture_output=True,text=True,timeout=timeout)
 (OUT/(name+'.log')).write_text(r.stdout+r.stderr);results.append(dict(name=name,passed=r.returncode==0,exitCode=r.returncode,summary=(r.stdout+r.stderr).strip()))
 print(('PASS ' if r.returncode==0 else 'FAIL ')+name,flush=True)
 if r.returncode:raise RuntimeError(r.stdout+r.stderr)
 return r.stdout
java=a.java_home/'bin/java';javac=a.java_home/'bin/javac'
tracked=sorted((ROOT/'app/src/main/java').rglob('*.java'))+[Path(__file__),ROOT/'tests/EudInput95Test.java',ROOT/'tests/EudInput95UiTest.java.in',ROOT/'tests/EudPhysical95Test.java',ROOT/'tests/native_eud_input95.cpp']
before={str(f.relative_to(ROOT)):sha(f) for f in tracked};nativeBefore={str(f.relative_to(ROOT)):sha(f) for f in (ROOT/'native-engine').rglob('*.h')}
inputs={}
for ident in ['r3h3hgy5','97RxyDYs','dDzjhH8B']:
 path=a.audit_dir/(ident+'.chk');inputs[str(path)]=sha(path)
complete=False
try:
 if not a.skip_native:
  run('native-compile',['g++','-std=c++17','-O1','-I'+str(ROOT/'native-engine'),ROOT/'tests/native_eud_input95.cpp','-o',OUT/'native-input'])
  run('native-actions',[OUT/'native-input'])
 # Compile every production Java source against the actual target SDK, without packaging stale native libraries.
 gen=OUT/'generated/org/openbw/androidtest/BuildConfig.java';gen.parent.mkdir(parents=True,exist_ok=True)
 gen.write_text('package org.openbw.androidtest; public final class BuildConfig {public static final boolean DEBUG=false;public static final String APPLICATION_ID="org.openbw.androidtest",BUILD_TYPE="release",VERSION_NAME="1.1.1";public static final int VERSION_CODE=95;}')
 sources=sorted((ROOT/'app/src/main/java').rglob('*.java'))+[gen,ROOT/'tests/EudPhysical95Test.java'];argfile=OUT/'java-sources.txt';argfile.write_text('\n'.join('"'+str(f)+'"'for f in sources)+'\n')
 run('android-api35-compile',[javac,'-encoding','UTF-8','--release','8','-classpath',a.android_jar,'-d',OUT/'api-classes','@'+str(argfile)])
 run('physical-mapping',[java,'-cp',str(OUT/'api-classes')+os.pathsep+str(a.android_jar),'org.openbw.androidtest.EudPhysical95Test'])
 run('metadata-compile',[javac,'--release','8','-d',OUT/'metadata-classes',SRC/'EudInput95.java',ROOT/'tests/EudInput95Test.java'])
 run('original-key-metadata',[java,'-cp',OUT/'metadata-classes','org.openbw.androidtest.EudInput95Test',*[a.audit_dir/(ident+'.chk')for ident in ['r3h3hgy5','97RxyDYs','dDzjhH8B']]])
 # Reuse only the established AWT graphics shims and caller-extracted original art.
 base=a.baseline94/'build-native/reported-status93';shutil.copytree(base/'android',OUT/'android',dirs_exist_ok=True)
 assets=OUT/'assets';shutil.copytree(base/'assets',assets,dirs_exist_ok=True)
 for slot in ('0','1','2'):
  fonts=a.baseline94/'build-native/lobby-ui94/assets'/slot/'font'
  if fonts.exists():shutil.copytree(fonts,assets/slot/'font',dirs_exist_ok=True)
 color=OUT/'android/graphics/Color.java';code=color.read_text().replace('public class Color{','public class Color{public static final int BLACK=0xff000000;');color.write_text(code)
 log=OUT/'android/util/Log.java';log.parent.mkdir(parents=True,exist_ok=True);log.write_text('package android.util;public class Log{public static int w(String tag,String text,Throwable error){return 0;}}')
 pkg=OUT/'org/openbw/androidtest';pkg.mkdir(parents=True,exist_ok=True)
 bridge=(base/'org/openbw/androidtest/NativeBridge.java').read_text()
 bridge=bridge.replace('final class NativeBridge {','''final class NativeBridge {
 static byte[] currentChk;static byte[] chk(){return currentChk;}
 static final java.util.ArrayList<int[]>calls=new java.util.ArrayList<>();
 static void command(int op,int a,int b,int c,int d){calls.add(new int[]{op,a,b,c,d});}
 static int[]last(){return calls.get(calls.size()-1);}
''')
 if 'static void minimap(Bitmap' not in bridge:bridge=bridge.replace('static void cargoWire(Bitmap bitmap,int index){}','static void cargoWire(Bitmap bitmap,int index){} static void minimap(Bitmap bitmap){}')
 (pkg/'NativeBridge.java').write_text(bridge)
 from run_lobby_ui94 import method
 (pkg/'NativeResults.java').write_text('package org.openbw.androidtest;final class NativeResults{'+method((SRC/'NativeResults.java').read_text().replace('  static String fit','  public static String fit'),'fit')+'}')
 surface=(SRC/'NativeSurface.java').read_text();names=['refreshEudInput95','clearEudInput95','drawEudKeysButton95','eudKey95','drawEudKeys95','controlGroupScale','controlGroupRows','uiLine','panel','menuButton','menuActionButton']
 methods='\n'.join(method(surface,name) for name in names)
 (pkg/'EudInput95UiTest.java').write_text((ROOT/'tests/EudInput95UiTest.java.in').read_text().replace('/* PRODUCTION_METHODS */',methods))
 real=[SRC/(name+'.java')for name in ['EudInput95','NativeArt','NativeHud','NativePortrait','NativeScenarioText','ClassicFontCipher','CommandHint','CommandSlots','GameLanguage','PortText','NativeMapInfo','MenuHotkeys','MenuLabels']]
 jar=a.baseline94/'build-native/json-20240303.jar';files=sorted((OUT/'android').rglob('*.java'))+sorted(pkg.glob('*.java'))+real
 run('popup-ui-compile',[javac,'-encoding','UTF-8','--release','8','-cp',jar,'-d',OUT/'ui-classes',*files])
 run('popup-original-art',[java,'-Djava.awt.headless=true','-Xmx256m','-cp',str(OUT/'ui-classes')+os.pathsep+str(jar),'org.openbw.androidtest.EudInput95UiTest',assets,OUT,a.audit_dir/'r3h3hgy5.chk',ROOT/'app/src/main/assets/native/commands.json'])
 complete=True
finally:
 sourceUnchanged=before=={str(f.relative_to(ROOT)):sha(f) for f in tracked};nativeUnchanged=nativeBefore=={str(f.relative_to(ROOT)):sha(f) for f in (ROOT/'native-engine').rglob('*.h')}
 report=dict(build=95,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=complete and sourceUnchanged and (a.skip_native or nativeUnchanged),complete=complete,sourceUnchanged=sourceUnchanged,nativeSourcesUnchanged=nativeUnchanged,skipNative=a.skip_native,sourceSha256=before,nativeSourceSha256={}if a.skip_native else nativeBefore,inputSha256=inputs,results=results,captures=[str(f.relative_to(ROOT))for f in sorted(OUT.glob('*.png'))],limitations=['Host action and AWT UI tests with production methods/original caller art; no physical Android input or Bluetooth keyboard test.','A touch pulse lasts32 simulationframes; physical press/release uses the actual held duration.','Real original map trigger effects, multiplayer viewpoint and full replay/save are exercised by separate EUD runtime tests.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit(1)
