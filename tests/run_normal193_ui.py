#!/usr/bin/env python3
"""Execute the actual widescreen/large-group UI policy and review its narrow diff."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import subprocess
import zipfile
from run_lobby_ui94 import method

ROOT = Path(__file__).resolve().parents[1]
SURFACE = 'app/src/main/java/org/openbw/androidtest/NativeSurface.java'
BASE_SHA = '1bc54c75ec60172d5f9f93600d0cbdad930a46dbfa54209de54056442ec94c50'

HARNESS = r'''
import java.util.*;
public final class LargeGroups193Test {
  static int checks;
  static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  static final class Prefs {
    Map<String,Object> values=new HashMap<>();int applies;
    boolean getBoolean(String k,boolean d){Object v=values.get(k);return v instanceof Boolean?(Boolean)v:d;}
    Prefs edit(){return this;} Prefs putInt(String k,int v){values.put(k,v);return this;}
    Prefs putFloat(String k,float v){values.put(k,v);return this;}
    Prefs putBoolean(String k,boolean v){values.put(k,v);return this;}
    Prefs remove(String k){values.remove(k);return this;}void apply(){applies++;}
  }
  static final class Hud {boolean largeGroupIcons;}
  static final class Activity {
    int refreshes;void runOnUiThread(Runnable r){r.run();}void refreshDisplayArea(){refreshes++;}
  }
  static final class Surface {
    Prefs prefs;Hud hud=new Hud();Activity activity=new Activity();int resizes;
    boolean largeGroupIcons,wide,overCamera,showGraphicsSwitch,enhancedEffects=true,smoothGraphics=true,
      muted,orderLines,nearbyDefenders=true,networkStats,allowZoom=true;
    int fps=60,resourcePercent=100,commandPercent=100,groupPercent=100,descriptionPercent=100,touchPercent=100;
    float speed=42,music=.65f,effects=1,zoom=1;Object c=new Object();float x=136,y=4;
    Runnable checkbox;boolean checked;int rows;
    Surface(Prefs p){prefs=p;/* LOAD */}
    void syncAudio(){}void resizeWorld(){resizes++;}
    void toggle(Object canvas,String label,boolean on,float px,float py,Runnable action){
      check(label.equals("Large unit group icons"),"Unexpected option extracted");
      check(px==162&&py==338,"Existing option row moved");
      rows++;checkbox=action;checked=on;
    }
    /* METHODS */
    void draw(){rows=0;checkbox=null;/* OPTION */ /* HUD */}
  }
  public static void main(String[] args){
    Surface defaults=new Surface(new Prefs());defaults.draw();
    check(!defaults.wide&&!defaults.largeGroupIcons&&!defaults.hud.largeGroupIcons,"Default policy changed");
    check(defaults.checkbox==null,"Default nonwide option visible");
    for(int mode=0;mode<3;mode++)for(boolean saved:new boolean[]{false,true}){
      Prefs p=new Prefs();p.putBoolean("large-group-icons",saved).putBoolean("wide",mode!=0).putBoolean("wide-over-camera",mode==2);
      Surface s=new Surface(p);s.draw();
      check(s.largeGroupIcons==saved,"Preference load lost choice");
      check(s.wide==(mode!=0)&&s.overCamera==(mode==2),"Widescreen preference load changed");
      check(s.rows==(mode==0?0:1),"Large group setting visible outside widescreen");
      check(s.hud.largeGroupIcons==(mode!=0&&saved),"Large group HUD active outside widescreen");
      if(mode==0){
        s.setWideMode(1);s.draw();
        check(s.rows==1&&s.checked==saved,"Enabling widescreen lost saved choice");
      }
      check(s.checkbox!=null,"Widescreen setting missing");
      s.checkbox.run();s.draw();
      boolean choice=!saved;
      check(s.largeGroupIcons==choice&&p.getBoolean("large-group-icons",saved)==choice,"Toggle not persisted");
      check(s.checked==choice&&s.hud.largeGroupIcons==choice,"Toggle not reflected in next HUD frame");
      Runnable stale=s.checkbox;int resizes=s.resizes,refreshes=s.activity.refreshes;
      s.setWideMode(0);s.draw();
      check(s.resizes==resizes+1&&s.activity.refreshes==refreshes+1,"Widescreen transition hooks lost");
      check(s.checkbox==null&&s.rows==0&&!s.hud.largeGroupIcons,"Turning widescreen off leaves setting active");
      check(s.largeGroupIcons==choice&&p.getBoolean("large-group-icons",saved)==choice,"Disabling widescreen erased choice");
      int writes=p.applies;stale.run();s.draw();
      check(s.largeGroupIcons==choice&&p.applies==writes,"Hidden stale callback toggled setting");
      Surface restarted=new Surface(p);restarted.draw();
      check(!restarted.wide&&!restarted.hud.largeGroupIcons&&restarted.checkbox==null,"Cold nonwide launch applies saved large setting");
      check(restarted.largeGroupIcons==choice,"Cold launch lost remembered choice");
      for(int enabled:new int[]{1,2}){
        restarted.setWideMode(enabled);restarted.draw();
        check(restarted.wide&&restarted.overCamera==(enabled==2),"Widescreen mode selection changed");
        check(restarted.rows==1&&restarted.checked==choice,"Reenabled mode did not restore setting");
        check(restarted.hud.largeGroupIcons==choice,"Reenabled mode did not apply remembered setting");
      }
    }
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"savedModeCases\":6}");
  }
}
'''


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def regions(source):
    option = next(line.strip() for line in source.splitlines() if 'toggle(c, "Large unit group icons"' in line)
    hud = next(line.strip() for line in source.splitlines() if 'hud.largeGroupIcons =' in line)
    load = '\n'.join(next(line.strip() for line in source.splitlines() if line.strip().startswith(key+' = prefs.getBoolean('))
                     for key in ('largeGroupIcons', 'wide', 'overCamera'))
    return {'option': option, 'hud': hud, 'load': load,
            'setWideMode': method(source, 'setWideMode'), 'saveSettings': method(source, 'saveSettings')}


def run_case(name, parts, output):
    directory = output/name
    directory.mkdir(parents=True, exist_ok=True)
    java = HARNESS.replace('/* LOAD */', parts['load']).replace('/* METHODS */', parts['setWideMode']+'\n'+parts['saveSettings'])
    java = java.replace('/* OPTION */', parts['option']).replace('/* HUD */', parts['hud'])
    file = directory/'LargeGroups193Test.java'
    file.write_text(java)
    jdk = ROOT/'.tools/jdk-17.0.21+9/bin'
    compiled = subprocess.run([str(jdk/'javac'), '--release', '8', '-d', str(directory), str(file)], capture_output=True, text=True)
    (directory/'compile.log').write_text(compiled.stdout+compiled.stderr)
    compiled.check_returncode()
    result = subprocess.run([str(jdk/'java'), '-cp', str(directory), 'LargeGroups193Test'], capture_output=True, text=True)
    (directory/'run.log').write_text(result.stdout+result.stderr)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    a = parser.parse_args()
    assert sha(a.baseline_source) == BASE_SHA
    with zipfile.ZipFile(a.baseline_source) as z:
        original = {n.removeprefix('StarDroid-1.9.2/'): hashlib.sha256(z.read(n)).hexdigest()
                    for n in z.namelist() if not n.endswith('/')}
        old = z.read('StarDroid-1.9.2/'+SURFACE).decode()
    current = (ROOT/SURFACE).read_text()
    before, after = regions(old), regions(current)
    assert after['hud'] == 'hud.largeGroupIcons = wide && largeGroupIcons;'
    assert after['option'].startswith('if (wide) toggle(') and 'if (!wide) return;' in after['option']
    # Restoring only these two statements must reproduce the entire published181 Surface.
    restored = current.replace(after['hud'], before['hud']).replace(after['option'], before['option'])
    assert restored == old, 'Unexpected unrelated Surface change'
    assert current.count('hud.largeGroupIcons =') == 1
    render = method(current, 'draw')
    assert render.index(after['hud']) < render.index('hud.draw(c, world, logicalWidth, zoom, clock);')
    assert 'draw(c,dt);' in method(current, 'renderCanvas')
    assert all(before[n] == after[n] for n in ('load', 'setWideMode', 'saveSettings'))

    protected = {}
    prefixes = ('native/', 'native-libs/', 'patches/', 'app/src/main/java/', 'app/src/main/res/')
    for file, digest in original.items():
        if (file.startswith(prefixes) or file == 'scripts/prepare_native.py') and file != SURFACE:
            assert sha(ROOT/file) == digest, ('Unrelated production change', file)
            protected[file] = digest
    for folder in ('native', 'native-libs', 'patches', 'app/src/main/java', 'app/src/main/res'):
        present = {str(p.relative_to(ROOT)) for p in (ROOT/folder).rglob('*') if p.is_file()}
        expected = {n for n in original if n.startswith(folder+'/')}
        assert present == expected, ('Unexpected production inventory', folder)
    historical = {n: h for n, h in original.items() if n.startswith('validation/')}
    assert historical and all(sha(ROOT/n) == h for n, h in historical.items())
    inputs = {SURFACE: sha(ROOT/SURFACE), 'tests/run_normal193_ui.py': sha(__file__),
              'tests/run_lobby_ui94.py': sha(ROOT/'tests/run_lobby_ui94.py'), **protected}
    output = ROOT/'build-native/normal193-ui'
    positive = run_case('candidate', after, output)
    positive.check_returncode()
    result = json.loads(next(line[7:] for line in positive.stdout.splitlines() if line.startswith('RESULT ')))
    negatives = {}
    for name, parts in [('published181', before),
                        ('ungated-hud', {**after, 'hud': before['hud']}),
                        ('visible-off', {**after, 'option': before['option']}),
                        ('stale-callback', {**after, 'option': after['option'].replace('if (!wide) return; ', '')})]:
        negative = run_case(name, parts, output)
        assert negative.returncode != 0 and 'AssertionError:' in negative.stderr, ('Negative control accepted', name)
        message = next(line for line in negative.stderr.splitlines() if 'AssertionError:' in line)
        negatives[name] = {'failedAsExpected': True, 'exitCode': negative.returncode, 'reason': message,
                           'logSha256': sha(output/name/'run.log')}
    assert all(sha(ROOT/n) == h for n, h in inputs.items())
    report = {'passed': True, 'version': '1.9.3', 'build': 182,
              'baselineSourceSha256': BASE_SHA, 'sourceSha256': inputs,
              'sourceUnchangedDuringRun': True, 'result': result,
              'negativeControls': negatives, 'candidateProcessExitCode': positive.returncode,
              'candidateRunLogSha256': sha(output/'candidate/run.log'),
              'testedRegionSha256': {n: hashlib.sha256(s.encode()).hexdigest() for n, s in after.items()},
              'changedProductionJavaFiles': [SURFACE], 'unchangedProductionFiles': len(protected),
              'historicalReceiptsPreserved': len(historical),
              'review': ['Only the option visibility/callback and effective HUD assignment changed.',
                         'Stored preference remains intact when widescreen is off; both enabled modes restore it.',
                         'The sole HUD assignment is gated before drawing; all downstream NativeHud code is unchanged.',
                         'All other Surface content, including build181 button alignment, is byte-identical.'],
              'scope': 'Actual extracted production preference load/save, widescreen handler, option callback and HUD assignment execute in a Java host adapter.',
              'physicalAndroidTested': False,
              'limits': ['Host adapters record UI registration, preference writes and resize callbacks; no phone UI or native rendering run is claimed.',
                         'Native sources and libraries remain unchanged; prior validated build181/180 native behavior is retained.']}
    (ROOT/'validation/normal193-ui.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed': True, 'build': 182, 'result': result, 'negativeControls': len(negatives),
                      'unchangedProductionFiles': len(protected), 'historicalReceiptsPreserved': len(historical)}))


if __name__ == '__main__':
    main()
