#!/usr/bin/env python3
"""Record actual wrapped glyph selection for mixed player, system and scenario text."""
import argparse
import os
import shlex
import shutil
import sys
import subprocess
import tempfile
from pathlib import Path
from run_room_picker199 import method

root = Path(__file__).resolve().parents[1]
src = root / 'app/src/main/java/org/openbw/androidtest'
font = (src / 'NativeArt.java').read_text()
methods = '\n'.join(method(font, signature) for signature in (
    '    int measure(', '    private int measureLiteral203(', '    List<String> lines(',
    '    List<String> wrap203(', '    float draw(', '    float drawStyled203('))
program = r'''package org.openbw.androidtest;
import java.util.*;
import java.text.*;
final class Test203 {
 static final class Canvas {final List<String> ink=new ArrayList<>();}
 static final class Bitmap {int cp,argb,color;Bitmap(int cp,int argb,int color){this.cp=cp;this.argb=argb;this.color=color;}}
 static final class PortText{static String text(String s){return s.equals("Cancel")?"Translated":s;}}
 static final Object PIXELS=new Object(),OUTLINE_PIXELS137=new Object();
 static final class RemasteredArt{static Object replacement(Bitmap b){return b;}static void draw(Canvas c,Bitmap b,float x,float y,Object mode){if(b.cp!=32)c.ink.add(b.cp+"/"+b.argb+"/"+b.color+"/"+Math.round(y));}}
 static final class Cache<T>{T get(String s,int mode){return null;}T put(String s,int mode,T item,int size){return item;}}
 static final class Presentation{boolean enabled(){return true;}}
 static final class Font {
  final int argb,height=10; final boolean game=true;
  final Presentation presentationFont=new Presentation();
  final Cache<Integer> widths165=new Cache<>();final Cache<List<String>> wraps165=new Cache<>();
  Font(int argb){this.argb=argb;}void prepareTextCaches165(){}
  int advance(int cp){return cp<32?0:1;}Bitmap glyph(int cp,int color){return new Bitmap(cp,argb,color);}
  /* PRODUCTION */
 }
 static void check(boolean ok,String message){if(!ok)throw new AssertionError(message);}
 public static void main(String[] args){
  String[] rows=new String[13];Arrays.fill(rows,"");
  rows[0]="A:\u0002 map";rows[1]="A:\u0007 own";
  GameChat203 chat=new GameChat203("rows",rows,"02000000000",Arrays.asList(
      GameChat203.Line.player(3,"[W] ","Cancel😀Cancel","Cancel"),
      GameChat203.Line.player(4,"","Cancel","Cancel")));
  Font base=new Font(0),blue=new Font(123),magenta=new Font(456),cyan=new Font(789);Canvas c=new Canvas();
  base.drawStyled203(c,chat.text,0,0,7,0,2,12,at->{
    int slot=chat.slotAt(at);return slot==1?blue:slot==3?magenta:slot==4?cyan:null;});
  Map<Integer,StringBuilder> glyphs=new HashMap<>();for(String ink:c.ink){String[] p=ink.split("/");
    glyphs.computeIfAbsent(Integer.parseInt(p[1]),k->new StringBuilder()).appendCodePoint(Integer.parseInt(p[0]));}
  check(glyphs.get(123).toString().equals("A"),"canonical name and body boundary");
  check(glyphs.get(456).toString().equals("Cancel😀Cancel"),"wrapping or localization changed sender span "+c.ink);
  check(glyphs.get(789).toString().equals("Cancel"),"duplicate text in another sender");
  check(glyphs.get(0).toString().equals("A:map:own[W]:Cancel:Cancel"),"default glyphs "+glyphs.get(0));
  check(c.ink.stream().anyMatch(s->s.startsWith("111/0/7/")),"native local body color");
  System.out.println("PASS production glyphs: wrapped multilingual and duplicate text, literal player names, sender-only colors, default body colors");
 }
}'''.replace('/* PRODUCTION */', methods)
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--core',type=Path,help='Directory containing StarDat.mpq, BrooDat.mpq and patch_rt.mpq')
parser.add_argument('--map',type=Path,help='Retail (4)Opposing City States 98 map')
args=parser.parse_args()
if bool(args.core)!=bool(args.map):
    parser.error('--core and --map must be supplied together')

compiler = shutil.which('javac') or str(next((root/'.tools').glob('jdk-*/bin/javac')))
java = str(Path(compiler).with_name('java'))
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp) / 'Test203.java'
    path.write_text(program)
    subprocess.run([compiler,'--release','8','-encoding','UTF-8','-d',tmp,path,src/'GameChat203.java'],check=True)
    subprocess.run([java,'-cp',tmp,'org.openbw.androidtest.Test203'],check=True)

if args.core:
    with tempfile.TemporaryDirectory() as tmp:
        out=Path(tmp)
        subprocess.run([sys.executable,root/'tests/create_eud_chat101.py','--output-dir',out],check=True)
        flags=['-w','-O0','-g0','-std=c++17','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE',
               '-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
        subprocess.run([*shlex.split(os.environ.get('CC','cc')),'-O0','-c','vendor/libsmacker/smacker.c','-o',out/'smacker.o'],cwd=root,check=True)
        subprocess.run([*shlex.split(os.environ.get('CXX','c++')),*flags,'tests/native_chat_color203.cpp',
                        'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'native'],cwd=root,check=True)
        subprocess.run([out/'native',args.core.resolve(),out/'chat101-eud.scx',args.map.resolve()],cwd=root,check=True)
