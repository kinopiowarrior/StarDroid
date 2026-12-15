#!/usr/bin/env python3
"""Exercise the production music controller, AudioTrack loop and native sound allocator."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import tempfile

from run_map_details92 import extract_method

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / 'app/src/main/java/org/openbw/androidtest'
FIXTURES = ROOT / 'tests/audio197'
SURFACE = APP / 'NativeSurface.java'
METHODS = ('startAudio197', 'music', 'musicRace162', 'musicTrack140', 'advanceMusic',
           'canNextMusicTrack', 'canRadio223', 'toggleRadio223', 'nextMusicTrack', 'syncAudio')


def run(command):
    done = subprocess.run(command, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if done.returncode:
        raise RuntimeError(done.stdout or f'{command[0]} returned {done.returncode}')
    return done.stdout.strip()


def java_tools():
    roots = ([Path(os.environ['JAVA_HOME'])] if 'JAVA_HOME' in os.environ else []) + sorted((ROOT / '.tools').glob('jdk-*'))
    for root in roots:
        if (root / 'bin/javac').is_file():
            return root / 'bin/javac', root / 'bin/java'
    return 'javac', 'java'


def compiler():
    if os.environ.get('CXX'):
        return shlex.split(os.environ['CXX'])
    if shutil.which('clang++'):
        return ['clang++']
    ndk = sorted((ROOT / '.tools').glob('android-ndk-*/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++'))
    if ndk and os.uname().machine == 'x86_64':
        return [ndk[-1], '--target=x86_64-unknown-linux-gnu', '--gcc-toolchain=/usr']
    return ['g++']


def java_checks(out, tables):
    src = SURFACE.read_text()
    body = []
    for name in METHODS:
        start = re.search(r'^  (?:private|static) (?:void|boolean|int) '+name+r'\(', src, re.M)
        if not start:
            raise ValueError('Missing ' + name)
        body.append(extract_method(src, start))
    harness = (FIXTURES / 'music_checks.java.in').read_text()
    (out/'MusicChecks.java').write_text(harness.replace('@PRODUCTION_METHODS@','\n'.join(body)))
    (out/'OutputChecks.java').write_text((FIXTURES/'output_checks.java.in').read_text())
    stubs = re.split(r'^// ([\w.]+)\n', (FIXTURES/'android_stubs.java.in').read_text(), flags=re.M)
    for name, source in zip(stubs[1::2], stubs[2::2]):
        (out / (name.split('.')[-1]+'.java')).write_text(source)
    javac, java = java_tools()
    run([javac, '--release', '8', '-d', out, APP/'NativeAudio.java', APP/'MusicThemes.java', ROOT/'tests/MusicThemesTest.java', *out.glob('*.java')])
    return run([java, '-cp', out, 'org.openbw.androidtest.MusicChecks', *tables]).splitlines()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, help='Directory containing the three installed Classic archives')
    parser.add_argument('--report', type=Path, help='Write a JSON verification receipt')
    args = parser.parse_args()
    flags = [*compiler(), '-std=c++17', '-O0', '-g0', '-w', '-pthread', '-I'+str(ROOT/'native-engine')]
    results = []
    with tempfile.TemporaryDirectory(prefix='stardroid-audio-') as directory:
        out = Path(directory)
        tables = []
        if args.data:
            paths = {p.name.lower():p.resolve() for p in args.data.iterdir() if p.is_file()}
            archives = [paths[n] for n in ('patch_rt.mpq', 'broodat.mpq', 'stardat.mpq')]
            run([*flags, FIXTURES/'installed.cpp', '-o', out/'installed'])
            results.append(run([out/'installed', out, *archives]))
            tables = [out/'mapdata.dat', out/'mapdata.tbl']
        results.extend(java_checks(out, tables))
        run([os.environ.get('CC', 'cc'), '-O2', '-c', ROOT/'vendor/libsmacker/smacker.c', '-o', out/'smacker.o'])
        run([*flags,'-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
             '-I'+str(ROOT/'native-engine/ui'), '-I'+str(ROOT/'native-engine/web'), FIXTURES/'allocator.cpp',
             ROOT/'native/generated/wasm_backend.cpp', out/'smacker.o', '-o', out/'allocator'])
        results.append(run([out/'allocator']))
    print('\n'.join(results))
    if args.report:
        sources = [Path(__file__), *sorted(FIXTURES.glob('*')), ROOT/'tests/MusicThemesTest.java', APP/'MusicThemes.java',
                   APP/'NativeAudio.java', ROOT/'native/audio.h']
        checksums = {str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in sources}
        args.report.write_text(json.dumps(dict(build=197, items=[32,47], passed=True,
            installedTablesAndUnitWav=bool(args.data), physicalAndroidOutputTested=False,
            validated=results, sourceSha256=checksums,
            reference='https://github.com/fogofwarlabs/sc4j-scr/tree/49b5d9ce539f5eeda80ba8d5a217a2200bdcb464',
            scope='Native 48 kHz stereo PCM and production controller methods on a host; Android device lifecycle and errors use a deterministic AudioTrack double.',
            baseline196Observations=[
                'Saved effects/music 0.2/0.125: the first title track received 1.0/0.65 before the queued focus callback.',
                'Wasteland selected terran1.wav instead of terran2.wav at installed map-data row 2.',
                'A ninth map WAV evicted the first of eight active clips.',
                'An injected AudioTrack dead-object error made one open attempt, with zero successful writes after 500 ms.'],
            mobileChoices=['Campaign speech mute applies the original 750 centibel music reduction.',
                           'SFXData controls gameplay priority. Authored WAVs have independent streams.']),
            indent=2)+'\n')


if __name__ == '__main__':
    main()
