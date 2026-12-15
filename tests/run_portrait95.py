#!/usr/bin/env python3
"""Validate portrait centering against the real engine and original-art Java HUD.

Caller supplies the original game archives. Run run_reported_status93.py first to
prepare its Android/AWT adapter and original HUD assets; this runner keeps new
captures and outputs separately and never edits the build-93 reports.
"""
import argparse, hashlib, json, os, shutil, subprocess
from pathlib import Path
from run_lobby_ui93 import method

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
OUT=ROOT/'build-native/portrait95'
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('core',type=Path);p.add_argument('starcraft',type=Path)
p.add_argument('--java-home',type=Path)
p.add_argument('--adapter',type=Path,default=ROOT/'../StarDroid-1.1.1-UMS-test94/build-native/reported-status93')
p.add_argument('--json-jar',type=Path,default=ROOT/'../StarDroid-1.1.1-UMS-test94/build-native/json-20240303.jar')
p.add_argument('--report',type=Path,default=ROOT/'validation/portrait95.json')
p.add_argument('--skip-native-build',action='store_true')
a=p.parse_args();OUT.mkdir(parents=True,exist_ok=True)
records=[]
def digest(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def launch(name,command):
    exe=Path(str(command[0]))
    if exe.is_file() and not os.access(exe,os.X_OK):exe.chmod(exe.stat().st_mode|0o111)
    result=subprocess.run(list(map(str,command)),cwd=ROOT,capture_output=True,text=True)
    (OUT/(name+'.log')).write_text(result.stdout+result.stderr)
    records.append({'name':name,'passed':result.returncode==0,'results':[line for line in result.stdout.splitlines() if line.startswith(('PASS ','FAIL '))]})
    print(result.stdout+result.stderr,end='',flush=True)
    if result.returncode:raise RuntimeError(name+' failed')
def hashes():
    paths=[ROOT/'native/runtime.cpp',ROOT/'native/generated/wasm_main.cpp',ROOT/'native/generated/wasm_backend.cpp',
      *sorted((ROOT/'native').rglob('*.h')),
      *sorted((ROOT/'native-engine').rglob('*.h')),SRC/'NativeHud.java',SRC/'CommandHover.java',SRC/'CameraPan.java',SRC/'NativeSurface.java',
      Path(__file__),ROOT/'tests/native_portrait94.cpp',ROOT/'tests/Portrait94Test.java']
    return {str(path.relative_to(ROOT)):digest(path) for path in paths}
before=hashes();passed=False
inputs={str(path):digest(path) for path in [a.starcraft.resolve(),*[a.core.resolve()/name for name in ('STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq')]]}
binary=OUT/'native-portrait95'
try:
    if not a.skip_native_build:
        launch('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',OUT/'smacker.o'])
        launch('native-build',[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-rdynamic','-pthread',
          '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
          *['-I'+str(ROOT/'native-engine'/name) for name in ('','ui','web')],
          ROOT/'tests/native_portrait94.cpp',ROOT/'native/generated/wasm_backend.cpp',OUT/'smacker.o','-o',binary])
    launch('native',[binary,a.core.resolve(),a.starcraft.resolve(),OUT])
    from PIL import Image
    with Image.open(OUT/'portrait.ppm') as image:image.save(OUT/'portrait.png')
    adapter=a.adapter
    if not (adapter/'android').is_dir() or not (adapter/'assets').is_dir():
        raise RuntimeError('Prepare original HUD assets with tests/run_reported_status93.py first.')
    shutil.copytree(adapter/'android',OUT/'android',dirs_exist_ok=True)
    package=OUT/'org/openbw/androidtest';package.mkdir(parents=True,exist_ok=True)
    bridge=(adapter/'org/openbw/androidtest/NativeBridge.java').read_text()
    # A freshly regenerated adapter already has the optional build-94 stub.
    bridge=bridge.replace(' static void minimap(Bitmap bitmap){}','')
    bridge=bridge.replace('final class NativeBridge {','''final class NativeBridge {
 static List<int[]> commands=new ArrayList<int[]>();
 static void command(int op,int a,int b,int c,int d){commands.add(new int[]{op,a,b,c,d});}
 static void frame(Bitmap bitmap,int steps,double time){}
 static void minimap(Bitmap bitmap){}
''')
    (package/'NativeBridge.java').write_text(bridge)
    portrait_stub=(adapter/'org/openbw/androidtest/NativePortrait.java').read_text()
    if 'String[] c,int graphic)' not in portrait_stub:
        portrait_stub=portrait_stub.replace('NativePortrait(NativeArt a,byte[] b,String[] c){}',
            'NativePortrait(NativeArt a,byte[] b,String[] c){}NativePortrait(NativeArt a,byte[] b,String[] c,int graphic){}')
    (package/'NativePortrait.java').write_text(portrait_stub)
    surface=(SRC/'NativeSurface.java').read_text()
    routing={
      'touchUsesPortraitCamera':'if (h.centerUnit > 0) { centerPortrait(h.centerUnit); return; }' in method(surface,'touch'),
      'desktopUsesHudHits':'desktopHudHit=hud.hit(desktopX,desktopY);' in method(surface,'desktopPrimary'),
      'desktopReleaseDispatch':'activateDesktopHud(desktopHudHit)' in method(surface,'desktopPrimary'),
      'controllerClicksUseTouch':'else gamepadTouch(MotionEvent.ACTION_DOWN,now)' in method(surface,'gamepadClick') and 'else if(padTouchDrag)gamepadTouch(MotionEvent.ACTION_UP,now)' in method(surface,'gamepadClick'),
      'portraitCannotIssueWorldOrder':'hud.hit(x,y)!=null' in method(surface,'gamepadWorld'),
    }
    if not all(routing.values()):raise RuntimeError('Portrait input routing changed: '+repr(routing))
    methods=method(surface,'centerPortrait')+'\n'+method(surface,'activateDesktopHud')
    methods=methods.replace('private void','void')
    (package/'SurfacePortrait94.java').write_text('''package org.openbw.androidtest;
import android.graphics.*;
final class SurfacePortrait94 {
 NativeHud hud;CameraPan cameraPan=new CameraPan();
 static class Settings {boolean gridHotkeys;} Settings desktopSettings=new Settings();
 String hint="";double hintUntil,clock;int hintSupplyRace;Bitmap world;
 void sfx(String name){}
'''+methods+'\n}\n')
    java=a.java_home/'bin/java' if a.java_home else Path(shutil.which('java'))
    javac=a.java_home/'bin/javac' if a.java_home else Path(shutil.which('javac'))
    classes=OUT/'classes';classes.mkdir(exist_ok=True);jar=a.json_jar
    production=[SRC/(name+'.java') for name in ('NativeHud','NativeArt','ClassicFontCipher','NativeScenarioText','NativeMapInfo','GameLanguage','PortText','CommandSlots','CommandHint','CommandHover','CameraPan')]
    launch('hud-build',[javac,'--release','8','-cp',jar,'-d',classes,*sorted((OUT/'android').rglob('*.java')),*sorted(package.glob('*.java')),*production,ROOT/'tests/Portrait94Test.java'])
    launch('hud',[java,'-Djava.awt.headless=true','-cp',str(classes)+os.pathsep+str(jar),'org.openbw.androidtest.Portrait94Test',adapter/'assets',OUT,ROOT/'app/src/main/assets/native/commands.json'])
    passed=True
finally:
    stable=before==hashes();inputStable=all(digest(path)==value for path,value in inputs.items())
    report={'build':95,'passed':passed and stable and inputStable,'physicalAndroidTested':False,
      'cases':records,'routing':locals().get('routing',{}),'sourceSha256':before,'sourcesUnchangedDuringRun':stable,
      'callerInputSha256':inputs,'callerInputsUnchangedDuringRun':inputStable,
      'nativeBuildSkipped':a.skip_native_build,'nativeBinarySha256':digest(binary) if binary.exists() else None,
      'limits':['Java HUD and input methods use host Android/AWT adapters; no physical touch/mouse/controller device test.','Transmission and unit-ready announcement portraits intentionally have no selected-unit camera target.']}
    a.report.write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit('Failed or sources changed during run; rerun final validation.')
