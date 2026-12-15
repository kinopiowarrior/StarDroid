#!/usr/bin/env python3
"""Build actual minimap rendering/input tests; then render full Java HUD with original consoles.
Caller supplies original CORE_DIR and a base map. Android/AWT adapters and original
HUD art must have been prepared by run_reported_status93.py (its generated assets
are reused only; historical reports are never changed here).
"""
import argparse,hashlib,json,os,shutil,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('core',type=Path);p.add_argument('map',type=Path)
p.add_argument('--skip-build',action='store_true');p.add_argument('--javac',default='javac');p.add_argument('--java',default='java');a=p.parse_args()
out=root/'build-native/minimap94';out.mkdir(parents=True,exist_ok=True);captured=out/'captures';captured.mkdir(exist_ok=True);source=root/'app/src/main/java/org/openbw/androidtest';adapter=root/'build-native/reported-status93'
records=[]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def run(name,args):
    first=Path(args[0]);
    if first.is_file()and not os.access(first,os.X_OK):first.chmod(first.stat().st_mode|0o111)
    r=subprocess.run(list(map(str,args)),cwd=root,text=True,capture_output=True)
    (out/(name+'.log')).write_text(r.stdout+r.stderr)
    records.append({'name':name,'passed':r.returncode==0,'output':[line for line in r.stdout.splitlines()if line.startswith(('PASS ','FAIL '))]})
    print(('PASS 'if r.returncode==0 else 'FAIL ')+name,flush=True)
    if r.returncode:raise RuntimeError((r.stdout+r.stderr)[-6000:])
java_names=('NativeHud','NativeBridge','NativeSurface','NativeArt','ClassicFontCipher','NativeScenarioText','NativeMapInfo','GameLanguage','PortText','CommandSlots','CommandHint')
# Include the full prepared engine and native source tree, not just the changed
# renderer. In particular terrain94/owner94 helpers affect this compiled runtime.
native_dependencies=sorted(path for directory in ('native','native-engine','vendor/libsmacker')
                           for path in (root/directory).rglob('*') if path.is_file())
files=sorted(set([Path(__file__).resolve(),root/'tests/native_minimap94.cpp',root/'tests/native_ums_mapdata89.cpp',root/'tests/Minimap94Test.java',
                  root/'app/src/main/assets/native/commands.json',*[source/(name+'.java')for name in java_names],*native_dependencies]))
before={str(f.relative_to(root)):sha(f)for f in files};binary=out/'native-minimap94';passed=False
try:
    if not a.skip_build:
        run('smacker',['gcc','-O2','-c',root/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        run('native-build',['g++','-std=c++17','-O1','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(root/'native-engine'/path)for path in ('','ui','web')],root/'tests/native_minimap94.cpp',root/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',binary])
    run('native',[binary,a.core.resolve(),a.map.resolve(),captured])
    if not(adapter/'android').is_dir():raise RuntimeError('First prepare original HUD assets/Android adapters using run_reported_status93.py')
    shutil.copytree(adapter/'android',out/'android',dirs_exist_ok=True)
    package=out/'org/openbw/androidtest';package.mkdir(parents=True,exist_ok=True)
    bridge=(adapter/'org/openbw/androidtest/NativeBridge.java').read_text()
    # Be compatible with both the original93 adapter and its94 optional minimap stub.
    bridge=bridge.replace(' static void minimap(Bitmap bitmap){}','')
    bridge=bridge.replace(' static void cargoWire(Bitmap bitmap,int index){}', ' static int[] minimapPixels;static void minimap(Bitmap bitmap){bitmap.setPixels(minimapPixels,0,128,0,0,128,128);}\n static void cargoWire(Bitmap bitmap,int index){}')
    bridge=bridge.replace(' static int[] minimapPixels;', ' static int[] lastCommand;static void command(int op,int a,int b,int c,int d){lastCommand=new int[]{op,a,b,c,d};}static int[] minimapPixels;')
    (package/'NativeBridge.java').write_text(bridge)
    surface=(source/'NativeSurface.java').read_text();start=surface.index('  private void mini(float x, float y, boolean right) {');end=surface.index('\n  void back()',start)
    method=surface[start:end].replace('private void mini(', 'void mini(')
    (package/'Minimap94Surface.java').write_text('package org.openbw.androidtest;import android.graphics.*;final class Minimap94Surface{NativeHud hud;'+method+'}')
    shutil.copy2(adapter/'org/openbw/androidtest/NativePortrait.java',package/'NativePortrait.java')
    jar=root/'build-native/json-20240303.jar';classes=out/'classes';classes.mkdir(exist_ok=True)
    names=('NativeHud','NativeArt','ClassicFontCipher','NativeScenarioText','NativeMapInfo','GameLanguage','PortText','CommandSlots','CommandHint')
    run('java-build',[a.javac,'--release','8','-classpath',jar,'-d',classes,*sorted((out/'android').rglob('*.java')),*sorted(package.glob('*.java')),*[source/(name+'.java')for name in names],root/'tests/Minimap94Test.java'])
    run('hud',[a.java,'-Djava.awt.headless=true','-cp',str(classes)+os.pathsep+str(jar),'org.openbw.androidtest.Minimap94Test',adapter/'assets',captured,out,root/'app/src/main/assets/native/commands.json',adapter])
    from PIL import Image,ImageDraw
    sheet=Image.new('RGB',(640*3,220*3),(12,16,18));draw=ImageDraw.Draw(sheet)
    for row,shape in enumerate(('128x128','128x256','256x128')):
        for col,sample in enumerate((0,2,6)):
            frame=Image.open(out/(shape+'-z'+str(sample)+'-hud.png')).convert('RGB');crop=frame.crop((0,290,640,480));sheet.paste(crop,(col*640,row*220+30));draw.text((col*640+10,row*220+8),shape+'    zoom '+str((.5,1.,3.)[col]),fill='white')
    sheet.save(out/'minimap94-contact.png')
    passed=True
finally:
    after={str(f.relative_to(root)):sha(f)for f in files}
    report={'build':94,'passed':passed and before==after,'physicalAndroidTested':False,'buildSkipped':a.skip_build,'nativeDependencyCount':len(native_dependencies),'cases':records,'sourcesUnchanged':before==after,'sourceSha256':before,'nativeBinarySha256':sha(binary)if binary.exists()else None,'baseMapSha256':sha(a.map),'captures':21,'hudRenders':126,'limitation':'Original-art host renderer and Android/AWT adapter; no physical device screen capture.'}
    (root/'validation/minimap94.json').write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit(1)
