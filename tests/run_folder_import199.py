#!/usr/bin/env python3
"""Exercise actual folder routing, bounded SAF staging and the Activity worker lifecycle."""
from pathlib import Path
import argparse, hashlib, json, subprocess
from run_lobby_ui94 import method
from run_reimport175 import NAMES

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / 'app/src/main/java/org/openbw/androidtest'

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--jdk', type=Path, default=ROOT / '.tools/jdk-17.0.21+9')
    parser.add_argument('--json-jar', type=Path, default=ROOT / 'build-native/test-deps/json.jar')
    parser.add_argument('--baseline', type=Path, default=ROOT.parent / 'normal198')
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/folder-import199')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/folder-import199.json')
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    assert not any(out.iterdir()), 'Use an empty test output directory'
    generated = out / 'generated'
    generated.mkdir()
    classes = out / 'classes'
    classes.mkdir()
    names = list(dict.fromkeys(NAMES + ['GameFolderDocuments199', 'RemasteredDocuments', 'PortText']))
    production = [APP / (name + '.java') for name in names]
    saf = sorted((ROOT / 'tests/remastered_saf126').rglob('*.java'))
    template = ROOT / 'tests/FolderImport199Harness.java.in'
    fixture = ROOT / 'tests/fixtures/content128/base.zip'
    language_file = ROOT / 'app/src/main/assets/native/ui-languages.tsv'
    hint = 'Select the StarCraft folder containing Data and .build.info, or your original MPQ files.'
    translated = [line.split('\t') for line in language_file.read_text().splitlines() if line.startswith(hint + '\t')]
    assert len(translated) == 1 and len(translated[0]) == 9 and all(translated[0]), 'All nine picker translations required'
    tracked = production + saf + [APP / 'MainActivity.java', template, fixture, language_file,
        Path(__file__).resolve(), ROOT / 'tests/run_lobby_ui94.py', ROOT / 'tests/run_reimport175.py',
        ROOT / 'tests/run_import_generation166.py']
    before = {str(path.relative_to(ROOT)): sha(path) for path in tracked}
    activity = (APP / 'MainActivity.java').read_text()
    methods = '\n'.join(method(activity, name) for name in [
        'installGameContent199', 'importInstallationFolder199', 'beginRemasteredImport140'])
    harness = generated / 'FolderImport199Harness.java'
    harness.write_text(template.read_text().replace('/* METHODS */', methods))
    bridge = generated / 'NativeBridge.java'
    bridge.write_text('package org.openbw.androidtest; final class NativeBridge {static byte[] mapScenario(String path)throws java.io.IOException{throw new java.io.IOException("No native map fixture");}}\n')
    clock = generated / 'SystemClock.java'
    clock.write_text('package android.os; public final class SystemClock {public static long uptimeMillis(){return System.nanoTime()/1000000;}}\n')
    locales = generated / 'GameLocales149.java'
    locales.write_text('package org.openbw.androidtest; final class GameLocales149 {static String installedText(String value){return null;}}\n')
    steps = []
    def run(label, command):
        result = subprocess.run(list(map(str, command)), capture_output=True, text=True, timeout=180)
        (out / (str(len(steps)) + '.log')).write_text(result.stdout + result.stderr)
        if result.returncode:
            raise RuntimeError(label + ':\n' + (result.stdout + result.stderr)[-12000:])
        steps.append({'name': label, 'output': result.stdout.strip()})
        print(label, 'PASS', flush=True)
        return result.stdout
    javac, java = args.jdk / 'bin/javac', args.jdk / 'bin/java'
    run('Compile production folder importers and actual Activity methods', [javac,
        '-encoding', 'UTF-8', '-cp', args.json_jar, '-d', classes, *production, *saf, harness, bridge, clock, locales])
    prefix = [java, '-ea', '-Xmx384m', '-cp', str(classes) + ':' + str(args.json_jar)]
    current = run('Folder dispatch, safety, real classic transactions and worker lifecycle',
        prefix + ['org.openbw.androidtest.FolderImport199Harness', out / 'fixtures',
                  fixture.parent, ROOT / 'app/src/main/assets/missions', language_file])
    retained = run('Retained Remastered document-provider validation', prefix + [
        'org.openbw.androidtest.RemasteredSaf126Test', out / 'retained-saf'])
    baseline_source = args.baseline / 'app/src/main/java/org/openbw/androidtest/RemasteredDocuments.java'
    baseline_hash = sha(baseline_source)
    old_classes = out / 'baseline-classes'
    old_classes.mkdir()
    baseline_test = generated / 'BaselineFolder199.java'
    baseline_test.write_text('''package org.openbw.androidtest;
import java.io.*;import java.nio.file.*;
final class BaselineFolder199 {
  public static void main(String[] args)throws Exception {
    for(int mode=0;mode<2;mode++) {
      FolderImport199Harness.Provider p=new FolderImport199Harness.Provider();
      if(mode==0)p.classic(p.root);else p.casc(p.dir(p.root,"Wrapper"),"StarCraft");
      File target=new File(args[0],"baseline-"+mode);target.mkdirs();
      try{RemasteredDocuments.source(p,p.tree()).copyTo(target,(m,d,t)->true);throw new AssertionError("Baseline unexpectedly accepted folder");}
      catch(IOException error){if(!error.getMessage().contains("containing Data and .build.info"))throw error;}
    }
    System.out.println("RESULT {\\"passed\\":true,\\"reproduced\\":[\\"classic MPQ folder rejected\\",\\"wrapped CASC installation rejected\\"]}");
  }
}
''')
    run('Compile immutable 1.9.8 folder adapter reproduction', [javac, '-cp', str(classes) + ':' + str(args.json_jar),
        '-d', old_classes, baseline_source, baseline_test])
    old = run('Reproduce both old folder selection failures', [java, '-ea', '-cp',
        str(old_classes) + ':' + str(classes) + ':' + str(args.json_jar),
        'org.openbw.androidtest.BaselineFolder199', out / 'old'])
    assert baseline_hash == sha(baseline_source), 'Baseline changed during validation'
    assert before == {str(path.relative_to(ROOT)): sha(path) for path in tracked}, 'Sources changed during validation'
    result = json.loads(next(line[7:] for line in current.splitlines() if line.startswith('RESULT ')))
    report = {**result, 'sourceSha256': before, 'sourceUnchangedDuringRun': True,
        'jsonJarSha256': sha(args.json_jar),
        'baseline': {'sourceSha256': baseline_hash, 'result': json.loads(next(line[7:] for line in old.splitlines() if line.startswith('RESULT ')))},
        'retainedSaf': json.loads(next(line for line in retained.splitlines() if line.startswith('{'))),
        'testCases': [line[5:] for line in current.splitlines() if line.startswith('PASS ')],
        'physicalAndroidTested': False,
        'scope': 'Actual MainActivity folder routing, shared classic-content install helper and asynchronous worker extracted unchanged into a host adapter; production SAF selection/staging/transactions with authored providers and MPQs, nested ZIP, immutable 1.9.8 reproductions. Covers CASC root/wrappers and precedence without sibling merging, ambiguous installs, opaque IDs, unknown-size short reads, malformed/colliding paths, cycles/depth/size/count limits, atomic classic rollback, source-grant and lease balance, cancellation and destroyed Activity. New picker hint is read by production PortText in all nine built-in languages with no imported-language override. CASC decoding is an injected boundary; real Android file-provider UI and physical devices are not exercised.',
        'steps': steps}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({key: report[key] for key in ['passed', 'cases', 'checks', 'retainedSaf']}, indent=2))

if __name__ == '__main__':
    main()
