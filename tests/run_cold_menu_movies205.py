#!/usr/bin/env python3
"""Exercise cold-start movie registration, first hover, failed reads and cleanup on the production draw path."""
import shutil
import subprocess
import tempfile
from pathlib import Path
from run_menu_hover153 import block, method

root = Path(__file__).resolve().parents[1]
src = root / 'app/src/main/java/org/openbw/androidtest'
glue = (src/'NativeGlue.java').read_text()
surface = (src/'NativeSurface.java').read_text()
assert 'new NativeGlue(art, bin, pal, slide, launchFramePending199)' in method(surface, 'screen')
assert 'deferMainHover = initialMenu && bin.equals("glumain")' in glue
assert 'addMovie(w, a,' in glue and 'addMovie(options, spec,' in method(glue, 'classicEditorLayer147')

# Reuse the recording Canvas used for the menu motion and hover tests.
template = (root/'tests/menu199/NativeMenu.java.in').read_text().split('class HoverInput')[0]
template = template.replace('  @ACTION_ID@', method((src/'ReplayMenuLayout160.java').read_text(), 'actionId'))
template = template.replace('@WIDGET@', block((src/'NativeArt.java').read_text(), '  static final class Widget'))
template = template.replace('  String name;', '  String name; boolean deferMainHover;')
template = template.replace('    float brightness;', '    float brightness; double lastTime; static int closed; void close(){closed++;}')
template = template.replace('draws++;alpha=', 'draws++;lastTime=time;alpha=')
names = ['hasGlassPanel206','addMovie','close','slideDistance','bottomPanel203','shift','shiftY','campaignChoice',
         'transitionDuration','transitionDone','labelVisible','projector','projectorIntro',
         'startAppearance','brightnessFilter']
production = [block(glue, '  static final class Layer {'), *(method(glue, name) for name in names)]
production += [line for line in glue.splitlines() if 'static final ColorMatrixColorFilter DIM_' in line]
production += [block(glue, '  void draw(Canvas c, double dt, float viewportWidth) {')]
production = [line.replace('private static boolean hasGlassPanel206(', 'static boolean hasGlassPanel206(') for line in production]
template = template.replace('@METHODS@', '\n'.join(production).replace('private void addMovie(', 'void addMovie('))
cases = """
class ColdMenu205 {
  static void check(boolean b) {if (!b) throw new AssertionError();}
  public static void main(String[] args) {
    NativeArt.Dialog layout = new NativeArt.Dialog();
    check(!NativeGlue.hasGlassPanel206(layout));
    NativeArt.Widget panel = new NativeArt.Widget(); layout.widgets.add(panel);
    for (int type : new int[]{5, 14}) for (int flags : new int[]{0, 8, 0x40000, 0x40008, 0x42008}) {
      panel.type = type; panel.flags = flags;
      check(NativeGlue.hasGlassPanel206(layout) == (type == 5 && (flags & 8) != 0 && (flags & 0x40000) != 0));
    }
    for (int mode = 0; mode < 3; mode++) for (boolean cold : new boolean[]{true,false}) {
      RemasteredArt.mode=mode; NativeArt.Movie.closed=0;
      NativeGlue menu = new NativeGlue(); menu.name="glumain"; menu.slide=false; menu.deferMainHover=cold;
      int[] opened = new int[8]; NativeArt.Movie[] movies = new NativeArt.Movie[8];
      for (int i=0; i<8; i++) {
        final int clip=i;
        NativeArt.Widget w = new NativeArt.Widget(); w.id=2+i/2; w.w=w.h=45;
        NativeArt.Anim spec = new NativeArt.Anim(); spec.flags=(i%2==0 ? 4 : 12); spec.name="menu"+i+".smk";
        menu.addMovie(w,spec,()->{
          opened[clip]++;
          if (clip==7) throw new IllegalArgumentException("optional movie missing");
          return movies[clip]=new NativeArt.Movie();
        });
      }
      menu.hdLayers.addAll(menu.layers);
      Canvas canvas = new Canvas();menu.draw(canvas,0,640);
      for (int i=0;i<8;i++) {
        check(opened[i]==((!cold || i%2==0)?1:0));
        if(i%2==0)check(movies[i].draws==1);
      }
      // The first hover immediately draws frame zero. Its next frame advances the same movie.
      menu.hot=3;menu.draw(canvas,20,640);
      check(opened[3]==1 && movies[3].draws==1 && movies[3].lastTime==0);
      menu.draw(canvas,20,640);check(movies[3].draws==2 && movies[3].lastTime==20);
      menu.hot=5;menu.draw(canvas,5,640);menu.draw(canvas,10,640);
      check(opened[7]==1 && movies[6].draws==5);
      menu.hot=3;menu.draw(canvas,10,640);check(opened[3]==1 && movies[3].lastTime==0);
      menu.close();menu.close();
      check(NativeArt.Movie.closed==(cold?5:7));
      check(opened[1]==(cold?0:1) && opened[5]==(cold?0:1));
    }
    System.out.println("PASS cold and ordinary menu movie lifetimes in Classic, Remastered and Carbot");
  }
}
"""
with tempfile.TemporaryDirectory() as tmp:
    target=Path(tmp)/'ColdMenu205.java';target.write_text(template+cases)
    compiler = [shutil.which('javac')] if shutil.which('javac') else ['java','-m','jdk.compiler/com.sun.tools.javac.Main']
    subprocess.run([*compiler, '-d',tmp, str(src/'MenuMotion195.java'),str(target)],check=True)
    subprocess.run(['java','-cp',tmp,'org.openbw.androidtest.ColdMenu205'],check=True)
