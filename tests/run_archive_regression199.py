#!/usr/bin/env python3
"""Retain real ZIP/RAR routing and transactions after the folder-import refactor."""
import argparse
import hashlib
import importlib.util
import json
import os
import shutil
import subprocess
from pathlib import Path

from run_game_archive149 import rename_fixture
from run_game_content_import128 import JAVA_NAMES
from run_lobby_ui94 import method

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'app/src/main/java/org/openbw/androidtest'

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('jdk', 'json-jar', 'output'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/archive-regression199.json')
    args = parser.parse_args()
    out = args.output.resolve()
    assert not out.is_relative_to(ROOT), 'Keep mutated author-created fixtures outside the source package'
    out.mkdir(parents=True, exist_ok=True)
    for name in ('work', 'classes', 'mutated'):
        shutil.rmtree(out / name, ignore_errors=True)
        (out / name).mkdir()

    names = JAVA_NAMES + ['Hd2SpritePack', 'CarbotPack141', 'RemasteredPack', 'GameArchiveImport145',
                          'RemasteredLocales149', 'InstallationArchive140', 'ImportStaging170',
                          'ImportGeneration160', 'CoreImport175']
    production = [SRC / (name + '.java') for name in dict.fromkeys(names)]
    fixtures = ROOT / 'tests/fixtures/rar128'
    content = ROOT / 'tests/fixtures/content128'
    unrar_plan = json.loads((ROOT / 'third_party/unrar/BUILD.json').read_text())
    tracked = production + [SRC / 'MainActivity.java', Path(__file__),
        ROOT / 'tests/GameArchive149Harness.java.in', ROOT / 'tests/run_game_archive149.py',
        ROOT / 'tests/run_game_content_import128.py', ROOT / 'tests/run_lobby_ui94.py',
        ROOT / 'tests/run_native_rar128.py', ROOT / 'scripts/build_unrar.py',
        ROOT / 'third_party/unrar/BUILD.json', ROOT / unrar_plan['archive']]
    tracked += [ROOT / name for name in unrar_plan['patches']]
    tracked += [path for path in (ROOT / 'native/archive').iterdir() if path.is_file()]
    tracked += [path for folder in (fixtures, content, ROOT / 'app/src/main/assets/missions')
                for path in folder.rglob('*') if path.is_file()]
    tracked = sorted(set(tracked))
    binding = lambda: {path.relative_to(ROOT).as_posix(): sha(path) for path in tracked}
    before = binding()
    manifest = json.loads((fixtures / 'manifest.json').read_text())
    kinds = ('rar4', 'rar5', 'rar4-solid', 'rar5-solid', 'rar4-volume', 'rar5-volume',
             'rar4-solid-volume', 'rar5-solid-volume')
    for kind in kinds:
        record = next(item for item in manifest['archives'] if item['name'] == kind)
        destination = out / 'mutated' / kind; destination.mkdir()
        for name in record['volumes']:
            assert sha(fixtures / name) == record['sha256'][name], ('Fixture differs', name)
            (destination / name).write_bytes(rename_fixture((fixtures / name).read_bytes()))

    activity = (SRC / 'MainActivity.java').read_text()
    extracted = ('archiveWork170', 'importContent', 'installGameContent199',
                 'installationProgress145', 'cancellableImportProgress149')
    methods = '\n'.join(method(activity, name) for name in extracted)
    template = (ROOT / 'tests/GameArchive149Harness.java.in').read_text()
    # Keep the original tests; supply only the Android context directory hook
    # and check the current private staging root as well as the legacy cache.
    directory_hook = 'File getCacheDir(){return cache;}'
    assert template.count(directory_hook) == 1
    template = template.replace(directory_hook, directory_hook +
        ' File getNoBackupFilesDir(){return new File(root,"no-backup");}')
    cleanup = 'void clean()throws Exception{check(cache.list().length==0,"Temporary archive files removed");}'
    assert template.count(cleanup) == 1
    template = template.replace(cleanup,
        'void clean()throws Exception{check(cache.list().length==0,"Temporary archive files removed");'
        'File[] pending=archiveWork170().listFiles();'
        'check(pending==null||pending.length==0,"Private import staging removed");}')
    # The retained harness owns the CASC extraction boundary, not the production
    # generation validator. Supply its newer mandatory output files as authored
    # placeholders so that the real validation/commit path remains enabled.
    stub_output = 'Files.write(new File(output,"main_000.anim").toPath(),new byte[]{1,2,3});return 1;'
    assert template.count(stub_output) == 1
    template = template.replace(stub_output,
        'Files.write(new File(output,"main_000.anim").toPath(),new byte[]{1,2,3});'
        'File stars=new File(output,"sd/tileset/platform.spk");Files.createDirectories(stars.getParentFile().toPath());'
        'Files.write(stars.toPath(),new byte[]{1,2,3});'
        'Files.write(new File(output,"locale-info149.json").toPath(),"{}".getBytes("UTF-8"));return 1;')
    harness = out / 'GameArchive149Harness.java'
    harness.write_text(template.replace('/* METHODS */', methods))

    # Build the actual JNI decoder from the already pinned local source archive.
    # The Android builds use separate ABI directories and cannot be disturbed.
    spec = importlib.util.spec_from_file_location('archive_unrar199', ROOT / 'scripts/build_unrar.py')
    unrar = importlib.util.module_from_spec(spec); spec.loader.exec_module(unrar)
    host = out / 'build-host199'; host.mkdir(exist_ok=True)
    headers, library = unrar.build_unrar('host', output=host / 'unrar')
    jni = host / 'libstardroid_archive.so'
    commands = [
        ['g++', '-std=c++17', '-O2', '-fPIC', '-shared', '-fvisibility=hidden',
         '-I' + str(headers), '-I' + str(args.jdk.resolve() / 'include'),
         '-I' + str(args.jdk.resolve() / 'include/linux'), ROOT / 'native/archive/rar_extract.cpp',
         ROOT / 'native/archive/rar_jni.cpp', library,
         '-Wl,--version-script=' + str(ROOT / 'native/archive/exports.map'), '-o', jni],
        [args.jdk / 'bin/javac', '--release', '8', '-encoding', 'UTF-8', '-cp', args.json_jar,
         '-d', out / 'classes', *production, harness],
        [args.jdk / 'bin/java', '-ea', '-Xcheck:jni', '-Xmx256m', '-Djava.library.path=' + str(host),
         '-cp', str(out / 'classes') + os.pathsep + str(args.json_jar.resolve()),
         'org.openbw.androidtest.GameArchive149Harness', content, out / 'mutated', out / 'work',
         ROOT / 'app/src/main/assets/missions']]
    log = ''
    for command in commands:
        result = subprocess.run(list(map(str, command)), cwd=ROOT, capture_output=True, text=True, timeout=300)
        log += result.stdout + result.stderr
        (out / 'run.log').write_text(log)
        if result.returncode:
            raise RuntimeError(log[-12000:])
    assert binding() == before, 'Import source or fixture changed during validation'
    result = json.loads(next(line[7:] for line in log.splitlines() if line.startswith('RESULT ')))
    assert result['passed'] is True
    report = {**result, 'version': '1.9.9', 'build': 190, 'testedBuild': 190,
        'sourceSha256': before, 'sourcesUnchangedDuringRun': True,
        'extractedMainActivityMethods': list(extracted), 'nativeLibrarySha256': sha(jni),
        'jsonJarSha256': sha(args.json_jar), 'generatedHarnessSha256': sha(harness),
        'nativeBuild': json.loads((host / 'unrar/build-receipt.json').read_text()),
        'commands': [list(map(str, command)) for command in commands], 'runLogSha256': sha(out / 'run.log'),
        'testCases': [line[5:] for line in log.splitlines() if line.startswith('PASS ')],
        'realNativeRarDecoder': True, 'fixtureKind': 'Existing author-created redistributable fixtures only',
        'scope': 'Actual MainActivity file import and extracted installGameContent199 delegate, current private staging, ZIP and real JNI RAR4/RAR5 solid and multipart decoding, raw MPQ preservation, single-read streams, cancellation, path safety, transaction rollback, and sparse 6 GiB inode-preserving staging.',
        'limitations': ['CASC extraction and Classic companion conversion remain explicit author-controlled harness boundaries; their new behavior is tested by separate gates.',
                        'This retained file/archive suite does not exercise Android SAF itself; folder discovery has a separate gate.',
                        'The large expanded fixture uses sparse files; this does not claim a multi-GiB compressed stream transfer.',
                        'No physical Android phone was tested.'], 'physicalAndroidTested': False}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(log, end='')
    print(json.dumps({'passed': True, 'checks': result['checks'], 'report': str(args.report.relative_to(ROOT))}))

if __name__ == '__main__': main()
