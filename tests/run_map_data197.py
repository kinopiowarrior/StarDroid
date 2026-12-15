#!/usr/bin/env python3
"""Exercise DAT layout, EUD data/presentation and map-unit routing with original CC0 scenarios."""
import argparse
import io
import os
import shutil
from pathlib import Path
import struct
import subprocess
import tempfile
import wave

from create_content_import128 import mpq
from create_eud_vm95 import STR, base, memory, memory_condition
from create_ums_fixtures89 import action, chunk, condition, strings, trigger, unit

ROOT = Path(__file__).resolve().parents[1]


def tone(value):
    stream = io.BytesIO()
    with wave.open(stream, 'wb') as wav:
        wav.setparams((1, 1, 8000, 0, 'NONE', 'not compressed'))
        wav.writeframes(bytes([value]) * 64)
    return stream.getvalue()


def save_map(folder, name, sections, audio=None):
    files = {'staredit\\scenario.chk': b''.join(chunk(key, data) for key, data in sections.items())}
    files.update(audio or {})
    (folder / (name + '.scx')).write_bytes(mpq(files))


def maps(folder):
    sections = base('Data tests')
    # Use stock unit settings, including the Marine's 40 HP.
    sections['UNIx'] = bytes([1] * 228) + bytes(4168 - 228)
    sections['UNIT'] = unit(0, 0, 256, 256, 1)
    texts = strings(['Data tests', 'Authored map', 'staredit/wav/a.wav', 'x' * 300, 'before'])
    sections['STR '] = texts
    sound_char = STR + texts.index(b'a.wav')
    edit = lambda ch: memory(sound_char & ~3, ord(ch) << (8 * (sound_char % 4)),
                             mask=255 << (8 * (sound_char % 4)))
    sections['TRIG'] = trigger([condition(22)], [
        memory(0x662350, 99 * 256), action(44, group=0, unit=0, location=1, modifier=1),
        edit('b'), action(8, sound=0x10003), edit('c'), action(8, sound=3),
        edit('a'), action(8, sound=4)])
    files = {'staredit\\wav\\' + c + '.wav': tone(v) for c, v in [('a', 129), ('b', 160), ('c', 192)]}
    save_map(folder, 'data', sections, files)

    sections = base('Chat tests')
    # Match bytes from the actual player table and the recipient's chat ring.
    # Pack masks per aligned word, including UTF-8 sequences crossing a word.
    def matches(at, data):
        words = {}
        for i, byte in enumerate(data):
            addr = at + i
            shift = 8 * (addr % 4)
            mask, expected = words.get(addr & ~3, (0, 0))
            words[addr & ~3] = (mask | (255 << shift), expected | (byte << shift))
        return [memory_condition(addr, expected, mask=mask)
                for addr, (mask, expected) in words.items()]

    def answer(line, sender, name, unit_id):
        prefix = name.encode()
        body = prefix + b':' + bytes([7 if sender == 0 else 2]) + ' 日本語'.encode() + b'\0'
        conditions = matches(0x57eee0 + 36 * sender + 11, prefix + b'\0')
        conditions += matches(0x640b60 + 218 * line, body)
        return trigger(conditions, [action(45, group=0, unit=unit_id, value=1, modifier=8)])

    sections['TRIG'] = answer(10, 0, '藍', 110) + answer(0, 1, '샛별', 111) + answer(1, 0, '藍', 112)
    save_map(folder, 'chat', sections)

    for kind, invalid_owner in [('routing', None), ('closed', 1), ('active', 0)]:
        sections = base('Map unit routing')
        sections['SIDE'] = bytes([5, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 7])
        sections['UNIT'] = b''.join([
            unit(214, 0, 384, 384, 1), unit(214, 1, 896, 896, 2),
            unit(0, 0, 320, 752, 3), unit(1, 1, 512, 752, 4),
            unit(176, 0, 640, 752, 5), unit(178, 11, 832, 752, 6)])
        if invalid_owner is not None:
            sections['UNIT'] += unit(228, invalid_owner, 1152, 896, 7)
        sections['TRIG'] = b''
        save_map(folder, kind, sections)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--core', required=True, type=Path)
    args = p.parse_args()
    with tempfile.TemporaryDirectory(prefix='stardroid-data197-') as tmp:
        folder = Path(tmp)
        maps(folder)
        java_bin = ROOT / '.tools/jdk-17.0.21+9/bin'
        javac = java_bin / 'javac' if (java_bin / 'javac').exists() else shutil.which('javac')
        java = java_bin / 'java' if (java_bin / 'java').exists() else shutil.which('java')
        classes = folder / 'java'
        classes.mkdir()
        src = ROOT / 'app/src/main/java/org/openbw/androidtest'
        jar = ROOT / 'build-native/test-deps/json.jar'
        # Compile against the production application. The tests call only pure
        # presentation methods and never initialize the Android native loader.
        android = ROOT / '.tools/android-35/android.jar'
        cp = os.pathsep.join(map(str, [jar, android]))
        subprocess.run([javac, '--release', '8', '-encoding', 'UTF-8', '-cp', cp, '-d', classes,
                        '-sourcepath', src.parents[2], ROOT / 'tests/CapturedSound197Test.java'],
                       cwd=ROOT, check=True)
        subprocess.run([java, '-cp', os.pathsep.join([str(classes), cp]),
                        'org.openbw.androidtest.CapturedSound197Test'], check=True)
        smacker = folder / 'smacker.o'
        subprocess.run(['cc', '-O0', '-c', 'vendor/libsmacker/smacker.c', '-o', smacker], cwd=ROOT, check=True)
        cmd = [os.environ.get('CXX', 'c++'), '-std=c++17', '-O0', '-g0', '-w', '-pthread',
               '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
               '-Itests', '-Inative-engine', '-Inative-engine/ui', '-Inative-engine/web',
               'tests/native_map_data197.cpp', 'native/generated/wasm_backend.cpp', str(smacker),
               '-o', str(folder / 'probe')]
        subprocess.run(cmd, cwd=ROOT, check=True)
        subprocess.run([folder / 'probe', args.core.resolve(), folder], cwd=ROOT, check=True)


if __name__ == '__main__':
    main()
