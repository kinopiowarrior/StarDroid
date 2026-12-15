#!/usr/bin/env python3
"""Render the production dialogue, selection icons and control groups with original art.

The retained AWT adapter exercises Canvas calls on the host. Assets and PNG
captures stay outside the source tree; no physical Android rendering is implied.
"""
from pathlib import Path
import argparse, ast, hashlib, json, os, subprocess, textwrap, time
from run_cjk_ui116 import method

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'app/src/main/java/org/openbw/androidtest'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--extractor', type=Path, required=True)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--json-jar', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/interface125.json')
    args = parser.parse_args()
    out = args.output.resolve()
    if out.is_relative_to(ROOT):
        parser.error('Keep original game artwork and renders outside the source tree')
    out.mkdir(parents=True, exist_ok=True)
    names = ['RemasteredArt', 'RemasteredMenu', 'RemasteredFont', 'NativeArt', 'NativeHud', 'PortraitLayout134', 'GameMessageLayout113', 'PortText', 'GameLanguage',
             'ClassicFontCipher', 'CommandHint', 'CommandSlots', 'NativeGlue', 'NativeResults',
             'MenuLabels', 'MenuHotkeys', 'BriefingText', 'NativeMapInfo', 'NativeScenarioText', 'MapExpansion116']
    files = [SRC / (name + '.java') for name in names]
    files += [SRC / 'NativeSurface.java', ROOT / 'tests/Interface125Harness.java.in', Path(__file__),
              ROOT / 'tests/run_ui113.py', ROOT / 'tests/run_results46.py', ROOT / 'tests/run_menu_recovery.py',
              ROOT / 'tests/run_cjk_ui116.py', ROOT / 'app/src/main/assets/native/ui-languages.tsv']
    before = {str(path.relative_to(ROOT)): sha(path) for path in files}
    archives = [args.data / name for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')]
    inputs = {str(path.resolve()): sha(path) for path in archives + [args.extractor, args.json_jar]}
    assets = out / 'assets'
    targets = {'game/' + race + name + '.pcx' for race in 'ztp' for name in ('console', 'conover', 'pbrempt', 'pbrfull')}
    targets |= {'unit/cmdbtns/ticon.pcx', 'game/tfontgam.pcx', 'unit/cmdbtns/cmdicons.grp',
                'arr/portdata.dat', 'arr/portdata.tbl', 'game/icons.grp', 'font/font.gid',
                'rez/stat_txt.tbl', 'rez/statdata.bin', 'tileset/badlands.wpe', 'unit/wirefram/grpwire.grp'}
    targets |= {'unit/cmdbtns/' + race + 'cmdbtns.grp' for race in 'ztp'}
    targets |= {'dlgs/' + race + '.grp' for race in ('zerg', 'terran', 'protoss')}
    targets |= {'rez/statbtn' + race + '.bin' for race in 'ztp'}
    targets |= {prefix + 'font' + size + '.fnt' for prefix in ('font/', 'files/font/')
                for size in ('8', '10', '12', '14', '16', '16x', '32', '50')}
    for name in sorted(targets):
        for slot, archive in enumerate(archives):
            dest = assets / str(slot) / name
            dest.parent.mkdir(parents=True, exist_ok=True)
            result = subprocess.run([str(args.extractor), str(archive), name, str(dest)], capture_output=True)
            if result.returncode:
                dest.unlink(missing_ok=True)
    # Use the existing Canvas/bitmap implementation without rerunning old suites.
    adapter = (ROOT / 'tests/run_ui113.py').read_text()
    start = adapter.index(' tree=ast.parse(')
    end = adapter.index(' spec=importlib.util.spec_from_file_location', start)
    env = {'ROOT': ROOT, 'SRC': SRC, 'ast': ast}
    exec(compile(textwrap.dedent(adapter[start:end]), '<retained Android adapter>', 'exec'), env)
    sources = env['sources']
    sources.pop('org/openbw/androidtest/NativeScenarioText.java', None)
    sources['org/openbw/androidtest/NativePortrait.java']=sources['org/openbw/androidtest/NativePortrait.java'].replace('void close(){}','void refreshGraphics(NativeArt art){}void close(){}')
    sources['org/openbw/androidtest/NativeData.java']='package org.openbw.androidtest;class NativeData{static byte[] read(java.io.InputStream in,int max)throws java.io.IOException{java.io.ByteArrayOutputStream o=new java.io.ByteArrayOutputStream();byte[] b=new byte[4096];int n;while((n=in.read(b))!=-1){if(o.size()+n>max)throw new java.io.IOException();o.write(b,0,n);}return o.toByteArray();}}'
    sources['android/graphics/Typeface.java']=sources['android/graphics/Typeface.java'].replace('public int style;', 'public static Typeface createFromFile(java.io.File f){return new Typeface();}public int style;')
    sources['android/graphics/Paint.java']=sources['android/graphics/Paint.java'].replace('public float measureText(String text)', 'public boolean hasGlyph(String text){return true;}public float measureText(String text)')

    sources['org/openbw/androidtest/Hd2Movie.java'] = 'package org.openbw.androidtest;import android.graphics.*;class Hd2Movie{Hd2Movie(java.io.File f,int w,int h){}boolean draw(Canvas c,float x,float y,float w,float h,double t,boolean l,Paint p){return false;}void prepareFrame(double time,boolean loop){}boolean failed(){return true;}boolean hasFrame(){return false;}long durationMs(){return -1;}int displayWidth(){return 0;}int displayHeight(){return 0;}void close(){}}'
    sources['android/graphics/Bitmap.java'] = sources['android/graphics/Bitmap.java'].replace('public void recycle(){}', 'public int getAllocationByteCount(){return getWidth()*getHeight()*4;}public static Bitmap createBitmap(Bitmap src,int x,int y,int w,int h){Bitmap b=new Bitmap(w,h);b.image.setData(src.image.getSubimage(x,y,w,h).getData());return b;}public void recycle(){}')

    bridge = sources['org/openbw/androidtest/NativeBridge.java']
    bridge = bridge.replace('static void wire(Bitmap b,int n){}', '''static Bitmap groupWire;
 static void wire(Bitmap b,int n){if(groupWire!=null)new Canvas(b).drawBitmap(groupWire,null,new RectF(0,0,b.getWidth(),b.getHeight()),NativeArt.PIXELS);}''')
    bridge = bridge.replace('static int value(int a,int b){return ', 'static int value(int a,int b){if(a==21)return b%3==0?12:0;return ')
    sources['org/openbw/androidtest/NativeBridge.java'] = bridge
    surface = (SRC / 'NativeSurface.java').read_text()
    production = '\n'.join(method(surface, name) for name in ('drawGameMessage113','drawMessage203', 'controlGroupScale', 'controlGroupRows', 'drawControlGroups'))
    sources['org/openbw/androidtest/Interface125Harness.java'] = (ROOT / 'tests/Interface125Harness.java.in').read_text().replace('/* PRODUCTION_METHODS */', production)
    generated = []
    for name, content in sources.items():
        path = out / 'src' / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content)
        generated.append(path)
    steps = []
    def run(name, command):
        start = time.monotonic()
        process = subprocess.run(list(map(str, command)), capture_output=True, text=True)
        steps.append({'name': name, 'seconds': round(time.monotonic() - start, 2),
                      'exitCode': process.returncode, 'output': (process.stdout + process.stderr)[-12000:]})
        if process.returncode:
            raise RuntimeError(steps[-1]['output'])
        print(process.stdout, end='', flush=True)
        return process.stdout
    run('compile', [args.java_home / 'bin/javac', '--release', '8', '-encoding', 'UTF-8', '-cp', args.json_jar,
                    '-d', out / 'classes', *generated, *[SRC / (name + '.java') for name in names]])
    output = run('render', [args.java_home / 'bin/java', '-Djava.awt.headless=true', '-cp',
                           str(out / 'classes') + os.pathsep + str(args.json_jar), 'org.openbw.androidtest.Interface125Harness',
                           assets, out, ROOT / 'app/src/main/assets/native/ui-languages.tsv'])
    result = json.loads(next(line[7:] for line in output.splitlines() if line.startswith('RESULT ')))
    stable = all(sha(ROOT / path) == digest for path, digest in before.items())
    passed = result['passed'] and stable and all(sha(Path(path)) == digest for path, digest in inputs.items())
    report = {'version': '1.5.5', 'build': 125, 'passed': passed, 'sourceSha256': before,
              'inputSha256': inputs, 'sourcesUnchangedDuringRun': stable, 'result': result, 'steps': steps,
              'scope': 'Production Java HUD and Surface drawing methods using original game art and a host Canvas adapter. NativeBridge unit state is supplied by fixtures. Phone rendering is untested.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    if not passed:
        raise RuntimeError('Sources or inputs changed during testing')


if __name__ == '__main__':
    main()
