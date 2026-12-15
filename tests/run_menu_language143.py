#!/usr/bin/env python3
"""Run production menu/tip localization with hostile imported captions, no game assets."""
from pathlib import Path
import hashlib, json, os, re, shutil, subprocess
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
OUT=ROOT/'build-native/menu-language143'
OUT.mkdir(parents=True,exist_ok=True)
PKG=OUT/'org/openbw/androidtest';PKG.mkdir(parents=True,exist_ok=True)
java_home=os.environ.get('JAVA_HOME')
def executable(name):
 p=Path(java_home)/'bin'/name if java_home else None
 return str(p) if p and p.is_file() else shutil.which(name) or name
surface=(SRC/'NativeSurface.java').read_text()
# Extract production statements. Android drawing/native data are irrelevant to
# canonical text resolution, and the imported captions below are synthetic.
start=surface.index('  private String tipText() {');brace=surface.index('{',start);depth=1;end=brace+1
while depth:
 if surface[end]=='{':depth+=1
 elif surface[end]=='}':depth-=1
 end+=1
method=surface[start:end].replace('private String tipText()', 'String tipText()')
field=re.search(r'  private final String\[\] tips = [^;]+;',surface).group().replace('private final','final')
previous=re.search(r'"Previous Tip"[^\n]*\(\) -> (tipIndex = [^,]+), tips.length > 0',surface).group(1)
next_=re.search(r'"Next Tip"[^\n]*\(\) -> (tipIndex = [^,]+), tips.length > 0',surface).group(1)
(PKG/'SurfaceTips143.java').write_text('package org.openbw.androidtest; class SurfaceTips143 { int tipIndex;\n'+field+'\n'+method+'\nvoid previous(){'+previous+';}\nvoid next(){'+next_+';}\n}\n')
(PKG/'NativeArt.java').write_text('package org.openbw.androidtest; class NativeArt {static class Widget {String text; int flags;}}\n')
real=[SRC/'MenuLabels.java',SRC/'PortText.java',SRC/'InterfaceTips.java',ROOT/'tests/MenuLanguage143Test.java']
classes=OUT/'classes';classes.mkdir(exist_ok=True)
subprocess.run([executable('javac'),'-encoding','UTF-8','-d',str(classes),*map(str,real),str(PKG/'SurfaceTips143.java'),str(PKG/'NativeArt.java')],check=True)
p=subprocess.run([executable('java'),'-cp',str(classes),'org.openbw.androidtest.MenuLanguage143Test',str(ROOT/'app/src/main/assets/native/ui-languages.tsv')],capture_output=True,text=True)
print(p.stdout+p.stderr,end='');p.check_returncode()
assert 'prefs.getBoolean("show-tips", true)' in surface and 'prefs.edit().putBoolean("show-tips", !prefs.getBoolean("show-tips", true))' in surface
files=real+[SRC/'NativeSurface.java',ROOT/'app/src/main/assets/native/ui-languages.tsv',Path(__file__)]
report={'passed':True,'physicalAndroid':False,'result':p.stdout.strip(),'scope':'Production MenuLabels, PortText, InterfaceTips and extracted NativeSurface tip text/navigation; synthetic multilingual imported labels. No original game data or device rendering claim. Authored story/mission text remains imported.','sourceSha256':{str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest()for f in files}}
(ROOT/'validation/menu-language143.json').write_text(json.dumps(report,indent=2)+'\n')
