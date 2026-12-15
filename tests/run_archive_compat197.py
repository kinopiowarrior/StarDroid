#!/usr/bin/env python3
"""Rows 48/49. Run portable archive checks; add --core to exercise native UMS launches."""
import argparse
import json
from pathlib import Path
import random
import shutil
import struct
import subprocess
import tempfile

from create_mpq_zlib100 import archive as sector_archive
from create_ums_fixtures89 import chunk, mpq, scenario, strings
from run_cjk_engine116 import fixtures as locale_archive
from run_map_archive1911 import hash_name, make as fixed_archive

ROOT = Path(__file__).resolve().parents[1]
JAVA = ROOT / 'app/src/main/java/org/openbw/androidtest'


def command(*args):
    result = subprocess.run([str(it) for it in args], cwd=ROOT, text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=360)
    if result.returncode:
        raise RuntimeError(result.stdout[-6000:])
    return result.stdout


def sections(data):
    result = []
    p = 0
    while p < len(data):
        tag = data[p:p+4].decode('ascii')
        size, = struct.unpack_from('<I', data, p + 4)
        end = p + 8 + size
        assert end <= len(data)
        result.append((tag, data[p+8:end]))
        p = end
    return result


def map_cases(work):
    base = [(k, v) for k, v in sections(scenario('settings-human-only')) if k not in ('STR ', 'STRx', 'VER ')]
    legacy = strings(['Classic', 'Description'])
    label = b'Extended\0'
    wide = struct.pack('<II', 1, 8) + label
    cases = []
    def save(name, ver, tables, title, edition, more=()):
        content = base + [('VER ', struct.pack('<H', ver))] + tables + list(more)
        if edition == 1:
            content = [(k,v) for k,v in content if k not in ('TYPE','ERA ','UNIT','UNIx','UPGx','TECx','PTEx','PUPx','PUNI','TRIG','MBRF')]
            content += [('TYPE', b'RAWS'), ('ERA ', bytes(2)), ('UNIT', b''), ('PUNI', bytes(5700)), ('TRIG', b'')]
            # Classic maps carry these legacy tables even if no values differ from defaults.
            content += [('UNIS', bytes([1])*228 + bytes(4048-228)), ('UPGS',bytes([1])*46 + bytes(598-46)),
                        ('TECS', bytes([1])*24 + bytes(216-24)), ('UPGR',bytes(1748)), ('PTEC',bytes(912))]
        packed = b''.join(chunk(k,v) for k,v in content)
        if name == 'signed-strings':
            # A valid second view of a bounded STR payload, addressed in discovery order.
            table = strings(['Backtracked', 'Description'])
            inner = b'STR ' + struct.pack('<I', len(table)+8) + table
            packed += chunk('PACK', inner) + b'BACK' + struct.pack('<i', -(len(inner)+8))
        (work/(name+'.chk')).write_bytes(packed)
        (work/(name+'.scx')).write_bytes(mpq(packed))
        cases.append((name, title, str(edition)))
    save('旧版-map',205,[('STR ',legacy),('STRx',wide)],'Classic',2)
    save('remastered',206,[('STRx',wide),('STR ',legacy)],'Extended',2)
    save('placeholder',205,[('STR ',b''),('STRx',wide)],'Extended',2)
    save('retained-old-table',205,[('STR ',legacy),('STR ',b''),('STRx',wide)],'Classic',2)
    save('last-usable-extended',206,[('STRx',wide),('STRx',b''),('STR ',legacy)],'Extended',2)
    save('signed-strings',205,[('STR ',legacy)],'Backtracked',2)
    save('classic-edition',63,[('STR ',legacy)],'Classic',1)
    save('short-record',205,[('STR ',legacy)],'reject',2,[('UNIT', bytes(1))])
    (work/'scenarios.tsv').write_text(''.join('\t'.join(c)+'\n' for c in cases),encoding='utf-8')
    return [c[0] for c in cases]


def envelope_cases(work):
    blob, raw, where = fixed_archive('sector-encrypted-fix', base=512, wrapped=True)
    (work/'relocated-fix-key.scx').write_bytes(blob)
    expected = {'relocated-fix-key': raw}
    # Place the block table over unused trailing hash-table slots. Both complete
    # tables and all member bytes still fit inside this small authored archive.
    blob, raw, w = fixed_archive('raw', hn=16)
    slot = hash_name('staredit\\scenario.chk', 0) % 16
    assert slot < 15
    position = w['ht'] + 15*16
    blob[position:position+16] = blob[w['bt']:w['bt']+16]
    struct.pack_into('<I', blob, 20, position)
    (work/'overlap.scx').write_bytes(blob)
    expected['overlap'] = raw
    generator = random.Random(197)
    packed = bytes([18])*512 + bytes([73])*512 + bytes(generator.randrange(256) for _ in range(512))
    (work/'ordered-codecs.scx').write_bytes(sector_archive(packed, mixed=True, encrypted=True, sector=512))
    expected['ordered-codecs'] = packed
    (work/'envelopes.txt').write_text(''.join(n+'\n' for n in expected))
    return expected


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--core', type=Path)
    parser.add_argument('--receipt', type=Path)
    opts = parser.parse_args()
    jdk = ROOT/'.tools/jdk-17.0.21+9/bin'
    javac = jdk/'javac' if jdk.is_dir() else 'javac'
    java = jdk/'java' if jdk.is_dir() else 'java'
    cxx = shutil.which('clang++') or shutil.which('c++')
    if not cxx: raise RuntimeError('A host C++17 compiler is required')
    jar = ROOT/'build-native/json-20240303.jar'
    if not jar.is_file(): jar = ROOT/'.tools/android-35/android.jar'
    with tempfile.TemporaryDirectory(prefix='stardroid-map197-') as tmp:
        work = Path(tmp)
        names = map_cases(work)
        expected = envelope_cases(work)
        bridge = work/'NativeBridge.java'
        bridge.write_text('package org.openbw.androidtest; final class NativeBridge { static byte[] archiveText(String p) { return null; } }\n'
                          'final class GameLocales149 { static String campaignCode(){ return "en"; } static String code(String s){return s;} static String installedText(String s){return null;} }')
        files = ['MapExpansion116','LaunchTiming205','GameLanguage','NativeScenarioText','NativeMapInfo','NativeMapCheck',
                 'NativeMaps','NativeMapCatalog113','PortText','NativeMapArchive','NativeData','NearbyProtocol']
        classes = work/'classes'
        classes.mkdir()
        command(javac,'--release','8','-encoding','UTF-8','-cp',jar,'-d',classes,bridge,
                *[JAVA/(n+'.java') for n in files],ROOT/'tests/ArchiveCompat197Test.java')
        java_result = command(java,'-cp',str(classes)+':'+str(jar),'org.openbw.androidtest.ArchiveCompat197Test',work)
        command(cxx,'-std=c++17','-O0','-Inative-engine','tests/native_mission_extract.cpp','-o',work/'extract')
        for name, data in expected.items():
            for suffix in ('.scx','-copy.scx'):
                command(work/'extract',work/(name+suffix),'staredit\\scenario.chk',work/'decoded')
                assert (work/'decoded').read_bytes()==data,name
        name = b'WAV\\' + 'запуск'.encode('cp1251') + b'.WAV'
        archive, entries = locale_archive(work, [
            (name, b'French decoy', 0x40c, 0, False, False),
            (name, b'Unsupported platform', 0x409, 1, False, False),
            (name, b'Neutral Russian filename', 0, 0, True, True),
        ])
        command(cxx,'-std=c++17','-O0','-Inative-engine','tests/cjk_mpq116.cpp','-o',work/'names')
        locale_result = command(work/'names',archive,entries).strip()
        report = {'passed':True,'version':'1.9.16','items':[48,49],'portable':java_result.strip(),
                  'envelopeRoundTrips':list(expected),'rawFilenameAndLocaleLookup':locale_result,
                  'scenarios':names,'installedData':'not run',
                  'guardReview':'The CHK walker, expansion classifier, and engine retain visited offsets, signed in-file range checks and maximum section counts. MPQ table reads require physical bytes; this suite does not introduce zero filling.',
                  'selectionRegression':'On 1.9.15 a version-205 map with an empty STR placeholder and valid STRx supplied an empty map title.',
                  'reference':'sc4j-scr 49b5d9ce539f5eeda80ba8d5a217a2200bdcb464, MpqArchiveProtectionTest / ChkDispatchTest / ChkValidatorUtilsTest'}
        if opts.core:
            for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq'):
                if not (opts.core/name).is_file(): parser.error('Missing owned data: '+name)
            common=[cxx,'-std=c++17','-O0','-g0','-w','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE',
                    '-DOPENBW_NO_SDL_MIXER','-Itests','-Inative','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
            command('cc','-O0','-c','vendor/libsmacker/smacker.c','-o',work/'smacker.o')
            command(*common,'tests/native_archive_compat197.cpp','native/generated/wasm_backend.cpp',work/'smacker.o','-o',work/'load')
            log = command(work/'load',opts.core.resolve(),work)
            report['installedData'] = log.strip().splitlines()[-1]
        print(json.dumps(report,indent=2))
        if opts.receipt: opts.receipt.write_text(json.dumps(report,indent=2)+'\n')

if __name__ == '__main__':
    main()
