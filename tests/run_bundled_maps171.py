#!/usr/bin/env python3
"""Verify Weave-only packaging and non-destructive retirement using prior release assets."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'app/src/main/java/org/openbw/androidtest'
REMOVED = [
    'EclecticDefense_v1.scx', 'TerranObstacleCourse_v1.scx', 'ZergObstacleCourse_v1.scx',
    'StarDroid_UmsNamesTextCarrierLab.scx', 'StarDroid_UmsLightsStackingLab.scx',
]
WEAVE = ['app/src/main/assets/game/maps/Weave_v1.scx', 'app/src/main/assets/native/weave.scx']


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--previous-source', type=Path, required=True)
    parser.add_argument('--java-home', type=Path, required=True)
    parser.add_argument('--json-jar', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/bundled-maps171')
    args = parser.parse_args()
    assets = ROOT / 'app/src/main/assets'
    previous = args.previous_source.resolve() / 'app/src/main/assets'
    report_path = ROOT / 'validation/bundled-maps171.json'
    report_path.unlink(missing_ok=True)
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    (out / 'tmp').mkdir(exist_ok=True)
    inventory = sorted(p.relative_to(ROOT).as_posix() for p in assets.rglob('*')
                       if p.is_file() and p.suffix.lower() in ('.scm', '.scx'))
    assert inventory == WEAVE, f'Unexpected bundled map inventory: {inventory}'
    assert sha(ROOT / WEAVE[0]) == sha(ROOT / WEAVE[1]), 'Native and web Weave resources differ'
    assert json.loads((assets / 'ums/manifest.json').read_text()) == {'version': 1, 'maps': []}
    old_manifest = previous / 'ums/manifest.json'
    specs = json.loads(old_manifest.read_text())['maps']
    assert [s['filename'] for s in specs] == REMOVED, 'Unexpected old bundle fixture'
    fixture = [old_manifest]
    for entry in specs:
        path = previous / 'ums' / entry['filename']
        assert path.stat().st_size == entry['bytes'] and sha(path) == entry['sha256']
        assert not (assets / 'ums' / entry['filename']).exists()
        fixture.append(path)
    production = [SRC / (n + '.java') for n in (
        'NativeMaps', 'BundledUmsMaps', 'NativeMapCatalog113', 'NativeMapInfo',
        'NativeMapCheck', 'MapExpansion116', 'GameLanguage', 'NativeScenarioText',
        'GameDataOperation', 'MapImportState', 'MapImportTask', 'ArchiveImports', 'NativeArchive', 'ZipImportBounds')]
    test_names = ['BundledMaps171Test', 'Maps78Test', 'MapFiles92Test', 'MapImport92Test', 'MapCatalog114Test']
    tests = [ROOT / 'tests' / (n + '.java') for n in test_names]
    tracked = production + tests + [Path(__file__).resolve(), assets / 'ums/manifest.json', assets / 'ums/ATTRIBUTION.md'] + [ROOT / p for p in WEAVE]
    before = {p.relative_to(ROOT).as_posix(): sha(p) for p in tracked}
    inputs = {str(p): sha(p) for p in fixture + [args.json_jar, args.java_home / 'bin/java', args.java_home / 'bin/javac']}
    stubs = {
        'android/content/res/AssetManager.java': '''package android.content.res;
import java.io.*;
public final class AssetManager {
 private final File root;
 public AssetManager(File root){this.root=root;}
 public InputStream open(String path)throws IOException{return new FileInputStream(new File(root,path));}
}''',
        'org/openbw/androidtest/NativeBridge.java': '''package org.openbw.androidtest;
final class NativeBridge {static byte[] archiveText(String path){return null;}}''',
        'org/openbw/androidtest/GameLocales149.java': '''package org.openbw.androidtest;
final class GameLocales149 {static String campaignCode(){return "en";}}''',
    }
    generated = []
    for name, code in stubs.items():
        path = out / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(code, encoding='utf-8')
        generated.append(path)
    steps = []

    def run(name, command):
        start = time.monotonic()
        result = subprocess.run(list(map(str, command)), cwd=ROOT, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                encoding='utf-8', timeout=300)
        log = out / (name + '.log')
        log.write_text(result.stdout, encoding='utf-8')
        steps.append({'name': name, 'passed': result.returncode == 0,
                      'seconds': round(time.monotonic() - start, 3), 'logSha256': sha(log)})
        print(name, 'PASS' if result.returncode == 0 else 'FAIL', flush=True)
        print(result.stdout, end='', flush=True)
        result.check_returncode()
        return result.stdout.strip()

    run('compile', [args.java_home / 'bin/javac', '--release', '8', '-encoding', 'UTF-8',
                    '-cp', args.json_jar, '-d', out / 'classes', *production, *tests, *generated])
    classpath = os.pathsep.join(map(str, [out / 'classes', args.json_jar]))
    results = {}
    for name in test_names:
        extra = [assets, previous] if name == 'BundledMaps171Test' else []
        results[name] = run(name, [args.java_home / 'bin/java', '-Xmx256m', '-Dfile.encoding=UTF-8',
                                  '-Djava.io.tmpdir=' + str(out / 'tmp'), '-cp', classpath,
                                  'org.openbw.androidtest.' + name, *extra])
    stable = before == {p: sha(ROOT / p) for p in before}
    input_stable = all(sha(Path(p)) == value for p, value in inputs.items())
    report = {
        'testedBuild': 171, 'passed': stable and input_stable,
        'scope': 'Fresh asset inventory, actual Java collection/catalog/import methods and five old bundled payloads; desktop harness',
        'removedFiles': ['app/src/main/assets/ums/' + name for name in REMOVED],
        'assetMapInventory': [{'path': p, 'bytes': (ROOT / p).stat().st_size, 'sha256': sha(ROOT / p)} for p in inventory],
        'sourceSha256': before, 'inputSha256': inputs,
        'sourcesUnchangedDuringRun': stable, 'inputsUnchangedDuringRun': input_stable,
        'steps': steps, 'results': results,
        'upgradePolicy': 'Hide only original-sized, original-SHA256 retired maps whose available source metadata contains only the old bundled filename. Keep all map bytes and metadata for existing save/replay references. Explicit imports restore visibility using a persistent marker. Preserve different aliases, modified bytes, missing/corrupt metadata and symlinks.',
        'limits': [
            'Older releases did not distinguish bundled copies from explicit imports. A byte-identical, same-name pre-update import is indistinguishable and its listing is hidden. Its bytes remain; explicit reimport restores it.',
            'Native and legacy web source paths each retain Weave; they are one logical catalog map. Native release packaging admits only the native copy.',
            'Android asset access, campaign language and unused archive text access use desktop adapters. No physical Android UI, native gameplay, save/replay playback or device installation is claimed.',
        ],
    }
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    assert report['passed'], 'Sources or test fixtures changed during validation'


if __name__ == '__main__':
    main()
