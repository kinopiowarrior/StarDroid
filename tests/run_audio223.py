"""Check normal build audio against caller-owned StarCraft data. No Android device required."""
import argparse
import os
from pathlib import Path
import shlex
import struct
import subprocess
import sys
import tempfile

from create_audio_flow102 import make
from create_eud_archive101 import pack_files
from retail_voices222 import make_fixture

ROOT = Path(__file__).resolve().parents[1]


def replay_fixture(path):
    chk = bytearray(make())
    section = 0
    transmissions = 0
    while section < len(chk):
        size, = struct.unpack_from('<I', chk, section + 4)
        start = section + 8
        if chk[section:section + 4] == b'TRIG':
            for trigger in range(start, start + size, 2400):
                for action in range(trigger + 320, trigger + 2368, 32):
                    if chk[action + 26] == 7:
                        # Scenario string 11 references the stock Misc/Transmission.wav,
                        # so the test also works after the replay loses the outer map archive.
                        struct.pack_into('<I', chk, action + 8, 11)
                        transmissions += 1
        section = start + size
    assert transmissions == 1
    path.write_bytes(pack_files({'staredit\\scenario.chk': bytes(chk)}))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--java-home', type=Path)
    parser.add_argument('--json-jar', type=Path, default=ROOT / 'build-native/test-deps/json.jar')
    args = parser.parse_args()
    data = args.data.resolve()
    java_home = args.java_home or next(iter(sorted((ROOT / '.tools').glob('jdk-*'))), None)
    java = java_home / 'bin/java' if java_home else 'java'
    javac = java_home / 'bin/javac' if java_home else 'javac'
    cxx = shlex.split(os.environ.get('CXX', 'c++'))
    flags = ['-std=c++17', '-O0', '-g0', '-w', '-pthread', '-ffunction-sections', '-fdata-sections',
             '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
             '-Inative-engine', '-Inative-engine/ui', '-Inative-engine/web']

    def run(*command):
        subprocess.run(command, cwd=ROOT, check=True)

    with tempfile.TemporaryDirectory(prefix='stardroid-audio223-') as temporary:
        out = Path(temporary)
        for name in ('scenario_mixer223', 'menu_mixer224'):
            run(*cxx, *flags, 'tests/'+name+'.cpp', '-o', out/name)
            run(out/name)
        run(sys.executable, 'tests/run_menu224.py', *(['--java-home', java_home] if java_home else []))
        make_fixture(out/'units.scx')
        replay_fixture(out/'speech.scx')
        run('cc', '-O2', '-c', 'vendor/libsmacker/smacker.c', '-o', out/'smacker.o')
        run(*cxx, *flags, '-c', 'native/generated/wasm_backend.cpp', '-o', out/'backend.o')
        for label, arguments in [
            ('audio_parity223', [data/'StarDat.mpq', data/'BrooDat.mpq', data/'patch_rt.mpq', out/'units.scx']),
            ('audio_parity224', [data/'StarDat.mpq', data/'BrooDat.mpq', data/'patch_rt.mpq', out/'units.scx']),
            ('replay_wav223', [data, out/'speech.scx'])
        ]:
            run(*cxx, *flags, 'tests/'+label+'.cpp', out/'backend.o', out/'smacker.o', '-Wl,--gc-sections', '-o', out/label)
            run(out/label, *arguments)
        source = ROOT/'app/src/main/java/org/openbw/androidtest'
        java_sources = [source/(name+'.java') for name in ('NativeCampaign','NativeMapInfo','NativeScenarioText','MapExpansion116','GameLanguage')]
        for harness in ('PausedTransmission219Test','RescueCue151Test'):
            classes = out/harness
            classes.mkdir()
            run(javac,'--release','8','-cp',args.json_jar,'-d',classes,*java_sources,'tests/'+harness+'.java')
            run(java,'-cp',str(classes)+os.pathsep+str(args.json_jar),'org.openbw.androidtest.'+harness)


if __name__ == '__main__':
    main()
