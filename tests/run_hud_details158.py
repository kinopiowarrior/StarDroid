#!/usr/bin/env python3
"""Check exact status-row code with original Classic frames and bounded HD fixtures."""
from pathlib import Path
import argparse
import ast
import hashlib
import json
import subprocess
import zipfile
from run_lobby_ui94 import method

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'app/src/main/java/org/openbw/androidtest'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--java-home', type=Path, required=True)
    p.add_argument('--original-assets', type=Path, required=True)
    p.add_argument('--baseline-source', type=Path, required=True)
    p.add_argument('--output', type=Path, default=ROOT / 'build-native/hud-details158/check')
    a = p.parse_args()
    out = a.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    hud = (SRC / 'NativeHud.java').read_text()
    art = (SRC / 'NativeArt.java').read_text()
    remastered = (SRC / 'RemasteredArt.java').read_text()
    template = ROOT / 'tests/HudDetails157Harness.java.in'
    adapter = ROOT / 'tests/run_production_progress153.py'
    tracked = [SRC / 'NativeHud.java', SRC / 'NativeArt.java', SRC / 'RemasteredArt.java',
               template, Path(__file__), adapter, ROOT / 'tests/run_lobby_ui94.py']
    before = {str(f.relative_to(ROOT)): sha(f) for f in tracked}
    assets = {str(f.relative_to(a.original_assets)): sha(f)
              for f in a.original_assets.rglob('*') if f.is_file()}
    # Retained AWT raster boundary. Native decoding, text measurement, layout,
    # status filtering, badges and tooltip rectangles are production code.
    tree = ast.parse(adapter.read_text())
    assignment = next(n for n in ast.walk(tree) if isinstance(n, ast.Assign)
                      and any(isinstance(t, ast.Name) and t.id == 'graphics' for t in n.targets))
    graphics = ast.literal_eval(assignment.value)
    graphics['Bitmap.java'] = graphics['Bitmap.java'].replace('public int readCount;',
        'public void recycle(){} public int readCount;')
    graphics['RectF.java'] = graphics['RectF.java'].replace('public float width()',
        'public boolean contains(float x,float y){return x>=left&&x<right&&y>=top&&y<bottom;}public float width()')
    graphics['Paint.java'] = '''package android.graphics; public class Paint {
      boolean smooth; public void setFilterBitmap(boolean b){smooth=b;}
      public boolean isFilterBitmap(){return smooth;} }'''
    graphics['Color.java'] = graphics['Color.java'].replace('public static int rgb(',
        'public static int red(int c){return c>>>16&255;}public static int green(int c){return c>>>8&255;}public static int blue(int c){return c&255;}public static int rgb(')
    graphics['Canvas.java'] = graphics['Canvas.java'].replace('public void scale(',
        'public void translate(float x,float y){g.translate(x,y);}public void scale(')
    decoder = art[art.index('  static final class PCX {'):art.index('  static final class Font {')]
    font = art[art.index('  static final class Font {'):art.index('  /** Rasterize the installed Android sans font')]
    art_source = '''package org.openbw.androidtest;import android.graphics.*;
      import java.util.*;import java.text.*;import java.nio.charset.*;
      class NativeArt {static final Charset CP=Charset.forName("windows-1252");
      static final Paint PIXELS=new Paint();
      static class SystemFont {SystemFont(int h,int s,boolean w){}
        Bitmap glyph(int c,int[] s){throw new AssertionError("Unexpected fallback glyph "+c);}
        int advance(int c){throw new AssertionError("Unexpected fallback width "+c);}}
    ''' + '\n'.join(method(art.replace('  static int ', '  public static int '), n)
                    for n in ['u16', 'u32']) + decoder + font + '}'
    remastered_source = '''package org.openbw.androidtest;import android.graphics.*;import java.util.*;
      class RemasteredArt {static boolean hd; static Map<Bitmap,Bitmap> replacements=new IdentityHashMap<>();
      static Bitmap replacement(Bitmap b){return replacements.get(b);}
      static Bitmap groupBitmap(byte[] b,int id,Bitmap image){return image;}
    ''' + method(remastered.replace('  static void draw(', '  public static void draw('), 'draw') + '}'
    # Wider presentation-font fixture deliberately reproduces the overlapping
    # HD readout. This is not a claim to reproduce the unavailable retail font.
    support = '''package org.openbw.androidtest;import android.graphics.*;
      class PortText {static String language="en";static String text(String s){return s;}}
      class GameLanguage {static int glyphCode(int c){return c;}}
      class RemasteredFont {void selectLanguage(String language){}static RemasteredFont load(boolean e,int h,int s){return RemasteredArt.hd?new RemasteredFont():null;}
        boolean enabled(){return RemasteredArt.hd;}
        int advance(int c){return c<32?0:c==32?3:6;}
        Bitmap glyph(int c,int[] colors){if(c<=32)return null;int[] p=new int[6*8];
          for(int y=1;y<7;y++)for(int x=0;x<5;x++)if(y==1||y==6||x==0||x==4||((c+x+y)&3)==0)p[y*6+x]=colors[0];
          return Bitmap.createBitmap(p,6,8,Bitmap.Config.ARGB_8888);}}
    '''
    with zipfile.ZipFile(a.baseline_source) as z:
        entry = next(n for n in z.namelist() if n.endswith('/app/src/main/java/org/openbw/androidtest/NativeHud.java'))
        baseline = z.read(entry).decode()
    results = {}
    for label, source in [('before', baseline), ('fixed', hud)]:
        directory = out / label
        src = directory / 'src'
        classes = directory / 'classes'
        classes.mkdir(parents=True, exist_ok=True)
        methods = ['infoOffset136', 'informationBounds137', 'drawDetails', 'image', 'order', 'number', 'healthColor']
        if label == 'fixed':
            methods.append('detailIconRect157')
        extracted = '\n'.join(method(source.replace('  static int ', '  public static int '), name) for name in methods)
        start = source.index('        String life = title.length')
        end = source.index('        if (!showingCargo158)', start) if label == 'fixed' else source.index('        String second =', start)
        health = source[start:end]
        if label == 'before':
            health += 'lifeRight157 = 200 + infoOffset136(.4f) + tiny.measure(life) / 2f;'
        else:
            assert 'drawDetails(c, details, lifeRight157);' in source
        hud_source = '''package org.openbw.androidtest;import android.graphics.*;import java.util.*;
          class NativeHud {float extra;boolean compactConsole137;Bitmap consoleBitmap137;int race;
          NativeArt.PCX console; NativeArt.Font small,tiny;
          final Paint consolePaint137=new Paint(); Bitmap[] frames=new Bitmap[13], icons=new Bitmap[5];
          static class Hit {RectF rect;String help;} final List<Hit> hits=new ArrayList<>();
          String string(int id,String fallback){return fallback;}
          Bitmap frame(int id){return frames[id];}Bitmap icon(int id,int ramp){return icons[Math.max(0,id%5)];}
          float drawHealth(Canvas c,String[] title,String details){String[] values=details.split("\\n",2)[0].split("\\t");float lifeRight157=0;
        ''' + health + 'return lifeRight157;}\n' + extracted + '}'
        sources = {'android/graphics/' + name: body for name, body in graphics.items()}
        sources.update({'org/openbw/androidtest/NativeArt.java': art_source,
                        'org/openbw/androidtest/NativeHud.java': hud_source,
                        'org/openbw/androidtest/RemasteredArt.java': remastered_source,
                        'org/openbw/androidtest/Support.java': support,
                        'org/openbw/androidtest/HudDetails157Harness.java': template.read_text()})
        for name, body in sources.items():
            f = src / name
            f.parent.mkdir(parents=True, exist_ok=True)
            f.write_text(body)
        subprocess.run([str(a.java_home / 'bin/javac'), '--release', '8', '-d', str(classes),
                        *map(str, src.rglob('*.java'))], check=True)
        command = [str(a.java_home / 'bin/java'), '-Djava.awt.headless=true', '-cp', str(classes),
                   'org.openbw.androidtest.HudDetails157Harness', str(directory),
                   str(a.original_assets.resolve()), label]
        run = subprocess.run(command, text=True, capture_output=True)
        (directory / 'run.log').write_text(run.stdout + run.stderr)
        print(label, run.stdout + run.stderr)
        run.check_returncode()
        results[label] = json.loads(next(line[7:] for line in run.stdout.splitlines() if line.startswith('RESULT ')))
    assert results['before']['overlaps'] > 0, 'Baseline did not reproduce hidden HP/shields'
    assert results['fixed']['overlaps'] == 0
    assert results['before']['classicRasterSha256'] == results['fixed']['classicRasterSha256'], 'Classic status raster changed'
    assert before == {name: sha(ROOT / name) for name in before}, 'Source changed during validation'
    assert assets == {str(f.relative_to(a.original_assets)): sha(f) for f in a.original_assets.rglob('*') if f.is_file()}
    report = {'passed': True, 'testedBuild': 158, 'results': results, 'sourceSha256': before,
              'privateAssetsSha256': assets, 'baselineSourceSha256': sha(a.baseline_source),
              'physicalAndroidTested': False,
              'scope': 'Exact production readout, detail-row layout/draw/filter/hit code, NativeArt font/PCX/GRP decoders and RemasteredArt drawing on AWT. All races, Classic/HD/Carbot/fallback, 640/853/1040 widths, compact/expanded layout, 1-4 icons, short/long HP and shields, and 1x/1.5x/2x raster scales. Classic images compare against release156.',
              'limits': ['Original demo upgrade frames/icons/palette are used; font and HD/Carbot replacement textures are bounded fixtures, not retail HD artwork.', 'No Android phone or complete game screenshot claim.'],
              'renders': [{'file': str(f.relative_to(out)), 'sha256': sha(f)} for f in out.rglob('*.png')]}
    report_path = ROOT / 'validation/hud-details158.json'
    report_path.write_text(json.dumps(report, indent=2) + '\n')
    print('PASS', report_path)


if __name__ == '__main__':
    main()
