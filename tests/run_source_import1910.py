#!/usr/bin/env python3
"""Verify developer-source/test-data rejection through actual 1.9.10 import dispatch."""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import zipfile
from pathlib import Path

from create_content_import128 import mpq, archive
from run_lobby_ui94 import method
from run_reimport175 import NAMES

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'app/src/main/java/org/openbw/androidtest'
PUBLISHED_SHA = 'de9ebffb27b9e230cf0056e74ac01d76bda7ad1e52040c8148c25f4fa0669463'


def sha(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for chunk in iter(lambda: stream.read(1048576), b''):
            h.update(chunk)
    return h.hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('jdk', 'json-jar', 'source-zip', 'output'):
        p.add_argument('--' + name, required=True, type=Path)
    p.add_argument('--core', action='append', type=Path, default=[])
    p.add_argument('--report', type=Path, default=ROOT / 'validation/source-import1910.json')
    a = p.parse_args()
    out = a.output.resolve()
    assert not out.is_relative_to(ROOT), 'Keep generated/private input files outside the source package'
    out.mkdir(parents=True, exist_ok=True)
    assert not any(out.iterdir()), 'Use an empty output directory'
    assert sha(a.source_zip) == PUBLISHED_SHA, 'Use the unmodified published 1.9.9 source ZIP'
    fixtures = out / 'fixtures'; fixtures.mkdir()
    classes = out / 'classes'; classes.mkdir()
    generated = out / 'generated'; generated.mkdir()
    names = list(dict.fromkeys(NAMES + ['GameImportSource1910', 'GameArchiveImport145',
        'GameFolderDocuments199', 'RemasteredDocuments', 'PortText', 'ImportStaging170']))
    production = [SRC / (name + '.java') for name in names]
    android_stubs = sorted(path for path in (ROOT / 'tests/remastered_saf126/android').rglob('*.java'))
    template = ROOT / 'tests/SourceImport1910Harness.java.in'
    language = ROOT / 'app/src/main/assets/native/ui-languages.tsv'
    tracked = production + android_stubs + [SRC / 'MainActivity.java', template, language,
        Path(__file__).resolve(), ROOT / 'tests/create_content_import128.py',
        ROOT / 'scripts/rebuild_mission_mpq.py', ROOT / 'tests/run_lobby_ui94.py',
        ROOT / 'tests/run_reimport175.py', ROOT / 'tests/run_import_generation166.py']
    tracked += sorted((ROOT / 'app/src/main/assets/missions').glob('*-files.txt'))
    binding = lambda: {str(path.relative_to(ROOT)): sha(path) for path in tracked}
    before = binding()
    activity = (SRC / 'MainActivity.java').read_text()
    help_text = 'The StarDroid source download is developer code, not game data. Import files from your own StarCraft installation.'
    assert ('text(setup, "' + help_text + '"') in activity, 'Guidance must be visible in Game files options'
    assert 'results.add(group.name+": "+PortText.text(error.getMessage()))' in activity, 'Archive name must not prevent error translation'
    methods = '\n'.join(method(activity, name) for name in ('archiveWork170', 'importContent',
        'installGameContent199', 'installationProgress145', 'cancellableImportProgress149', 'importInstallationFolder199'))
    harness = generated / 'SourceImport1910Harness.java'
    harness.write_text(template.read_text().replace('/* METHODS */', methods))
    (generated / 'NativeBridge.java').write_text('package org.openbw.androidtest; final class NativeBridge {static byte[] mapScenario(String path)throws java.io.IOException{throw new java.io.IOException("No native map fixture");}}\n')
    (generated / 'GameLocales149.java').write_text('package org.openbw.androidtest; final class GameLocales149 {static String installedText(String value){return null;}}\n')
    (generated / 'SystemClock.java').write_text('package android.os; public final class SystemClock {public static long uptimeMillis(){return System.nanoTime()/1000000;}}\n')

    with zipfile.ZipFile(a.source_zip) as published:
        by_tail = lambda ending: next(n for n in published.namelist() if n.endswith('/' + ending))
        build = published.read(by_tail('app/build.gradle'))
        manifest = published.read(by_tail('app/src/main/AndroidManifest.xml'))
        old = {name: published.read(by_tail('tests/fixtures/content128/' + name))
               for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')}
        for name, data in old.items():
            (fixtures / ('published-' + name)).write_bytes(data)
        # Expand the actual published source outside the repository for a full SAF scan.
        source_tree = out / 'published-source'; source_tree.mkdir()
        published.extractall(source_tree)
    art = mpq({'unit\\protoss\\custom.grp': b'independently authored custom art fixture'})
    sound = mpq({'sound\\misc\\custom.wav': b'independently authored custom sound fixture'})
    legit = {name: art for name in old}
    put = lambda name, entries: (fixtures / name).write_bytes(archive(entries))
    put('legitimate.zip', legit)
    markers = {'app/build.gradle': build, 'app/src/main/AndroidManifest.xml': manifest}
    put('wrapped-source.zip', {'Wrapper/Project/' + key: value for key, value in {**markers, **old}.items()})
    put('nested-project.zip', {'Backup/source.zip': archive({**markers, **old})})
    put('source-and-casc.zip', {**markers, '.build.info': b'build', 'Data/data/data.000': b'data'})
    # Store instead of recompressing the whole release; only the outer input is generated.
    with zipfile.ZipFile(fixtures / 'nested-source.zip', 'w', zipfile.ZIP_STORED) as wrapped:
        wrapped.write(a.source_zip, 'Backup/renamed.zip')
    for path, data in markers.items():
        target = fixtures / 'wrapped-folder' / 'Outer' / 'Code' / path
        target.parent.mkdir(parents=True, exist_ok=True); target.write_bytes(data)
    put('mixed-fixture.zip', {'STARDAT.MPQ': art, 'patch_rt.mpq': old['patch_rt.mpq']})
    put('unrelated-project.zip', {**legit, **{k: v.replace(b'org.openbw.androidtest', b'com.example.otherapp') for k, v in markers.items()}})
    put('split-markers.zip', {**legit, 'One/app/build.gradle': build, 'Two/app/src/main/AndroidManifest.xml': manifest})
    put('single-marker.zip', {**legit, 'app/build.gradle': build})
    put('oversized-marker.zip', {**legit, **markers, 'app/build.gradle': build + b' ' * 65536})
    put('source-name.zip', legit)
    (fixtures / 'art-only.mpq').write_bytes(art)
    (fixtures / 'sound-only.mpq').write_bytes(sound)
    same_size = mpq({'sound\\custom.wav': bytes(48001)})
    assert len(same_size) == 50097 and all(same_size != value for value in old.values())
    (fixtures / 'same-size.mpq').write_bytes(same_size)
    commands = [[a.jdk / 'bin/javac', '--release', '8', '-encoding', 'UTF-8', '-cp', a.json_jar,
                 '-d', classes, *production, *android_stubs, *generated.glob('*.java')],
                [a.jdk / 'bin/java', '-ea', '-Xmx512m', '-cp', str(classes) + os.pathsep + str(a.json_jar),
                 'org.openbw.androidtest.SourceImport1910Harness', fixtures, out / 'work',
                 ROOT / 'app/src/main/assets/missions', a.source_zip, source_tree, language, *a.core]]
    outputs = []
    for index, command in enumerate(commands):
        result = subprocess.run(list(map(str, command)), cwd=ROOT, capture_output=True, text=True, timeout=300)
        (out / (str(index) + '.log')).write_text(result.stdout + result.stderr)
        if result.returncode:
            raise RuntimeError((result.stdout + result.stderr)[-14000:])
        outputs.append(result.stdout)
        print(result.stdout, end='', flush=True)
    result = json.loads(next(line[7:] for line in outputs[-1].splitlines() if line.startswith('RESULT ')))
    assert binding() == before, 'Sources changed during the test run'
    receipt = {**result, 'scope': 'Production Activity archive and folder dispatch, exact published source ZIP, opaque SAF providers, real transaction/receipt code, and independently authored compatible archives. Not a reproduction of the reporter\'s unavailable exact input.',
        'sourceSha256': before, 'sourceUnchangedDuringRun': True,
        'publishedSourceZipSha256': sha(a.source_zip), 'jsonJarSha256': sha(a.json_jar),
        'callerOwnedCoreSha256': {path.name: sha(path) for path in a.core},
        'generatedFixtureSha256': {str(path.relative_to(fixtures)): sha(path) for path in fixtures.rglob('*') if path.is_file()},
        'output': outputs[-1]}
    a.report.parent.mkdir(parents=True, exist_ok=True)
    a.report.write_text(json.dumps(receipt, indent=2) + '\n')
    print(a.report)


if __name__ == '__main__':
    main()
