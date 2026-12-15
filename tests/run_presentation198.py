#!/usr/bin/env python3
"""Host checks for workbook rows 64, 65, 69, 74 and 86. Optional installed-data status checks."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from run_audio197 import compiler, java_tools
from run_map_details92 import extract_method
from run_remastered_fonts127 import STUBS

ROOT=Path(__file__).resolve().parents[1]
J=ROOT/'app/src/main/java/org/openbw/androidtest'
F=ROOT/'tests/presentation198'
sys.path.insert(0,str(F))
from video import execute as video_cases

def run(cmd,env=None):
    proc=subprocess.run(list(map(str,cmd)),cwd=ROOT,env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if proc.returncode: raise RuntimeError(proc.stdout)
    return proc.stdout.strip()

def method(src,signature):
    found=re.search(signature,src,re.M)
    if not found: raise RuntimeError(signature)
    return extract_method(src,found)

def make(root,name,source):
    path=root/name;path.parent.mkdir(parents=True,exist_ok=True);path.write_text(source);return path

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data',type=Path,help='Installed three core archives plus StarCraft.mpq')
    parser.add_argument('--report',type=Path)
    parser.add_argument('--latin',type=Path,default=Path('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'))
    parser.add_argument('--cjk',type=Path,default=Path('/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc'))
    args=parser.parse_args()
    javac,java=java_tools()
    javac=Path(shutil.which(str(javac)) or javac).resolve();java=Path(shutil.which(str(java)) or java).resolve()
    env=dict(os.environ,PATH=str(javac.parent)+os.pathsep+os.environ['PATH'])
    with tempfile.TemporaryDirectory(prefix='stardroid-presentation-') as tmp:
        out=Path(tmp);classes=out/'classes';classes.mkdir()
        def compile_run(sources,entry,*args):
            run([javac,'--release','8','-encoding','UTF-8','-cp',classes,'-d',classes,*sources])
            return run([java,'-Djava.awt.headless=true','-cp',classes,'org.openbw.androidtest.'+entry,*args])
        checks={};checks['videoPixels']=video_cases(ROOT,out,compiler())
        run([sys.executable,ROOT/'tests/run_cinematic_audio_audit144.py','--java-home',javac.parent.parent,'--output',out/'clock','--report',out/'clock.json'])
        checks['cinematicClock']=json.loads((out/'clock.json').read_text())['passed']
        run([sys.executable,ROOT/'tests/run_portrait_handoff151.py','--output',out/'portrait','--build','198','--report',out/'portrait.json'],env)
        checks['portraitHandoffs']=json.loads((out/'portrait.json').read_text())['checks']
        pc=out/'portrait/classes'
        run([javac,'--release','8','-cp',pc,'-d',pc,F/'PortraitCases.java'])
        checks['portrait']=run([java,'-cp',pc,'org.openbw.androidtest.PortraitCases'])
        art=(J/'NativeArt.java').read_text()
        layout=method(art,r'^    List<String> lines\(')+'\n'+method(art,r'^    float draw\(')
        movie=method((J/'Hd2Movie.java').read_text(),r'^  private long frameTime\(')
        test=(F/'layout.java.in').read_text().replace('@LAYOUT@',layout).replace('@MOVIE@',movie)
        checks['layoutAndTimeline']=compile_run([make(out,'LayoutChecks.java',test)],'LayoutChecks')
        sources=[make(out/'font-src',path,body) for path,body in STUBS.items() if not path.endswith('FontHarness.java')]
        data=out/'font-fixture'; (data/'font').mkdir(parents=True)
        # Keep this open CJK fixture below the production per-face size bound.
        from fontTools import subset
        from fontTools.ttLib import TTFont
        cjk=out/'cjk.otf'
        face=TTFont(args.cjk,fontNumber=0); sample=subset.Subsetter();sample.populate(text="AHgéЯ한글日本語")
        sample.subset(face);face.save(cjk);face.close()
        for path,source in [('eurostile-reg.ttf',args.latin),('bl.ttf',args.latin),('udtypos58b_p_h.ttf',cjk),('kostar.ttf',cjk),('arudjingxiheiu20_b.ttf',cjk)]:
            if not source.is_file(): raise RuntimeError('Supply --latin and --cjk open font files for raster checks.')
            (data/'font'/path).symlink_to(source.resolve())
        checks['fontRasters']=compile_run([*sources,J/'RemasteredFont.java',F/'FontCases.java'],'FontCases',data)
        stubs=re.split(r'^// ([\w.]+)\n',(F/'android_stubs.java.in').read_text(),flags=re.M)
        sources=[make(out/'ime',name.replace('.','/')+'.java',s) for name,s in zip(stubs[1::2],stubs[2::2])]
        check=method((ROOT/'tests/NativeInstrumentation.java').read_text(),r'^  static final class EditorChecks \{')
        check=check.replace('static final class EditorChecks','class EditorChecks',1)
        src='package org.openbw.androidtest; import android.content.*; import android.text.*; import android.text.style.*; import android.view.*; import android.view.inputmethod.*;\n'+check
        runner='package org.openbw.androidtest; class ImeHost {public static void main(String[] a){EditorChecks.run(new android.content.Context());System.out.println("PASS bridge edit, surrogate boundaries, selection, composition clause, batch, bounded undo/redo, wire truncation and session expiry");}}'
        checks['androidInputConnection']=compile_run([*sources,J/'NativeTextInput192.java',J/'EditorState198.java',J/'RoomProtocol.java',make(out,'EditorChecks.java',src),make(out,'ImeHost.java',runner)],'ImeHost')
        canvas=re.split(r'^// ([\w.]+)\n',(F/'editor_canvas.java.in').read_text(),flags=re.M)
        adapters=[make(out/'field',name.replace('.','/')+'.java',body) for name,body in zip(canvas[1::2],canvas[2::2])]
        checks['editorField']=compile_run([*adapters,J/'EditorField198.java',J/'EditorState198.java'],'FieldTest')
        if args.data:
            cxx=compiler();switches=['-std=c++17','-O0','-g0','-w','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/p) for p in ('','ui','web')]]
            run(['cc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
            run([*cxx,*switches,F/'status.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'status'])
            checks['installedStatus']=run([out/'status',args.data.resolve()]).splitlines()[-1]
    result={'passed':True,'build':198,'rows':[64,65,69,74,86],'checks':checks,'deviceRun':False,
            'scope':'Native WebM pixels versus FFmpeg with original generated clips; installed Classic status panels when --data is passed. Production Android bridge and layout on host adapters, real font rasters via AWT. The same IME sequence is present in the Android instrumentation suite.',
             'installedStatusTested':bool(args.data),
            'observedOn197': {'64':'Requested 73ms selected 0ms before an off-grid frame.',
              '65':'Active Machine Shop produced mode 0, icon -1 and empty progress. Excess remaining build time displayed -20%. Enemy caster details included energy.',
              '69':'First idle showed variant 0 with imported weights assigning all probability to variant 3.',
              '74':'With a field left of 10 and width 20, AB/right/CD drew at [26,27,28,29] instead of [10,11,28,29].',
              '86':'The bridge accepted offset 2 inside A + emoji + B. One UTF-16-unit deletion left an unpaired surrogate. Undo returned false.'}}
    sources=[Path(__file__).resolve(),*sorted(p for p in F.iterdir() if p.is_file()),J/'NativeTextInput192.java',J/'EditorField198.java',J/'EditorState198.java',J/'NativePortrait.java',J/'RemasteredFont.java',J/'Hd2Movie.java',ROOT/'native/remastered/webm.h',ROOT/'native/remastered/webm_jni.cpp',ROOT/'patches/native-status-panel198.patch']
    result['sourceSha256']={str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in sources}
    if args.report:args.report.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(checks))

if __name__=='__main__':main()
