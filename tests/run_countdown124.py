#!/usr/bin/env python3
"""Check Android and browser HUD presentation against original-mission native samples."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SURFACE = 'app/src/main/java/org/openbw/androidtest/NativeSurface.java'
ASSET_DIRS = ['web', 'app/src/main/assets/game']
WEB_FILES = ['missions.js', 'ui-original.js', 'campaign.js', 'original.css']
JAVA = '''import java.nio.file.*;
class TimerHarness {
    static class NativeBridge {
        static String label;
        static int flag;
        static String text(int id) { if (id != 7) throw new AssertionError(id); return label; }
        static int value(int id, int index) { if (id != 32 || index != 0) throw new AssertionError(id); return flag; }
    }
    static class Font {
        String painted;
        void draw(Object c, String text, float x, float y, int width, int align, int color, int height) { painted = text; }
    }
    static class Hud { Font large = new Font(); }
    static class Controls { boolean controlGroups; }
    final Hud hud = new Hud();
    final Controls controls = new Controls();
    int missionCode, logicalWidth = 640, resourcePercent = 100;
    int controlGroupRows() { return 1; }
    float controlGroupScale() { return 1.0f; }
    void render(Object c) {
        /* PRODUCTION TIMER DRAW */
    }
    public static void main(String[] args) throws Exception {
        TimerHarness h = new TimerHarness();
        int frames = 0;
        for (String mission : args[1].split(",")) {
            h.missionCode = Integer.parseInt(mission);
            for (String sample : Files.readAllLines(Paths.get(args[0]))) {
                String[] fields = sample.split(" ");
                NativeBridge.label = fields[4]; NativeBridge.flag = Integer.parseInt(fields[3]);
                h.hud.large.painted = null;
                h.render(null);
                String expected = Integer.parseInt(fields[2]) > 0 ? fields[4] : null;
                if (!java.util.Objects.equals(expected, h.hud.large.painted))
                    throw new AssertionError(mission + "/" + fields[1] + " painted=" + h.hud.large.painted);
                frames++;
            }
        }
        System.out.println(frames);
    }
}
'''


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def hashes(files, root=ROOT):
    return {name: digest(root/name) for name in files}


def run_android(source, work, java_home, samples, codes):
    surface = (source/SURFACE).read_text()
    # Isolate the actual draw statements from NativeSurface's game/campaign branch.
    start = surface.index('String timer = NativeBridge.text(7);')
    end = surface.index('drawScenarioLeaderboard(c);', start)
    program = work/'TimerHarness.java'
    program.write_text(JAVA.replace('/* PRODUCTION TIMER DRAW */', surface[start:end]))
    javac = java_home/'bin/javac' if java_home else 'javac'
    java = java_home/'bin/java' if java_home else 'java'
    subprocess.run([javac, '--release', '8', program], check=True, capture_output=True)
    result = subprocess.run([java, '-cp', work, 'TimerHarness', samples, ','.join(map(str,codes))],
                            capture_output=True, text=True, timeout=30)
    return result


def run_web(source, work, samples):
    sample_file = work/'samples.json'
    sample_file.write_text(json.dumps(samples))
    result = subprocess.run(['node', ROOT/'tests/countdown124.cjs', source.resolve(), sample_file],
                            capture_output=True, text=True, timeout=30, check=True)
    return json.loads(result.stdout)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--native-receipt', type=Path, required=True, help='Output of tests/run_countdown_native124.py')
    p.add_argument('--baseline', type=Path, help='Optional exact 1.5.3 source for reproduction')
    p.add_argument('--java-home', type=Path, default=os.environ.get('JAVA_HOME'))
    p.add_argument('--report', type=Path, default=ROOT/'validation/countdown124.json')
    args = p.parse_args()
    native = json.loads(args.native_receipt.read_text())
    if not native['passed'] or native['sourceSha256'] != hashes(native['sourceSha256']):
        raise RuntimeError('Native tests must pass against these exact sources')
    sources = [SURFACE, 'missions.json', 'tests/run_countdown124.py', 'tests/countdown124.cjs']
    sources += [folder+'/'+name for folder in ASSET_DIRS for name in WEB_FILES]
    before = hashes(sources)
    samples = []
    for row in native['samples']:
        _, phase, ms, flag, label = row.split()
        samples.append(dict(phase=phase, milliseconds=int(ms), flag=int(flag), label=label))
    codes = [m['code'] for m in json.loads((ROOT/'missions.json').read_text())]
    results = {}
    with tempfile.TemporaryDirectory(prefix='timer124-') as tmp:
        work = Path(tmp)
        raw = work/'samples.txt'
        raw.write_text('\n'.join(native['samples'])+'\n')
        if args.baseline:
            old = run_android(args.baseline, work, args.java_home, raw, codes)
            if old.returncode == 0 or '/expired painted=0:00' not in old.stderr:
                raise RuntimeError('Expected 1.5.3 Android zero-timer reproduction: '+old.stderr)
            old_web = run_web(args.baseline/'web', work, samples)
            if old_web['passed'] or not old_web.get('error','').startswith('terran03/unset: visible=true'):
                raise RuntimeError('Expected 1.5.3 mission 3 zero-timer reproduction: '+str(old_web))
            results['baselineReproduced'] = {'android':True, 'webMission3':True}
        android = run_android(ROOT, work, args.java_home, raw, codes+[0])
        if android.returncode:
            raise RuntimeError(android.stderr)
        results['android'] = {'campaignEntries':len(codes), 'customCode':0, 'frames':int(android.stdout.strip())}
        for folder in ASSET_DIRS:
            results[folder] = run_web(ROOT/folder, work, samples)
            if not results[folder]['passed'] or results[folder]['frames'] != len(codes)*len(samples):
                raise RuntimeError(str(results[folder]))
    if before != hashes(before) or native['sourceSha256'] != hashes(native['sourceSha256']):
        raise RuntimeError('Source inputs changed during validation')
    report = {'version':'1.5.4', 'build':124, 'passed':True, 'sourceSha256':before,
        'results':results, 'native':native, 'scope':'Actual Android timer draw statements compiled with a recording font and bridge adapter; production web poll and text functions executed with DOM adapters plus verified stylesheet visibility rules. UI inputs are native labels from the original Zerg 4 mission test. Other campaign entries exercise display routing only. No physical Android device test.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(results))


if __name__ == '__main__':
    main()
