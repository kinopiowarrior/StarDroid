#!/usr/bin/env python3
"""Verify the 1.8 Android relabel against the exact delivered 1.7.9 build.

Requires both offline packager class trees, the two APKs, the delivered baseline
source ZIP, and the Android/JDK toolchain. It does not modify production files.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SOURCE = 'b0ba199ce0dea15e265efef38da0b7dec56ddc5291a7cafae98f8dd0b345ef24'
BASE_APK = 'abc72e5215b5b7a1374f5559b9d5a73e287d088186503cb112b08cfb93f16e02'
CERT = '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'
checks = 0


def need(ok, message):
    global checks
    checks += 1
    if not ok:
        raise AssertionError(message)


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def digest(path):
    return sha(path.read_bytes())


def class_parts(raw):
    need(raw[:4] == b'\xca\xfe\xba\xbe', 'Invalid Java class')
    count = struct.unpack_from('>H', raw, 8)[0]
    sizes = {3: 4, 4: 4, 5: 8, 6: 8, 7: 2, 8: 2, 9: 4, 10: 4,
             11: 4, 12: 4, 15: 3, 16: 2, 17: 4, 18: 4, 19: 2, 20: 2}
    position, index, pool = 10, 1, {}
    while index < count:
        tag = raw[position]
        position += 1
        if tag == 1:
            length = struct.unpack_from('>H', raw, position)[0]
            position += 2
        else:
            need(tag in sizes, 'Unknown constant-pool tag')
            length = sizes[tag]
        pool[index] = (tag, raw[position:position + length])
        position += length
        index += 2 if tag in (5, 6) else 1
    return raw[:10], pool, raw[position:]


def read_zip(path, prefix=''):
    with zipfile.ZipFile(path) as archive:
        need(archive.testzip() is None, 'ZIP CRC failure: ' + str(path))
        names = archive.namelist()
        need(len(names) == len(set(names)), 'Duplicate ZIP entry')
        need(all(n.startswith(prefix) and not Path(n).is_absolute()
                 and '..' not in Path(n).parts for n in names), 'Unsafe ZIP entry')
        return {n[len(prefix):]: archive.read(n) for n in names if not n.endswith('/')}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('baseline-source', 'baseline-apk', 'apk', 'old-classes',
                 'new-classes', 'tools', 'java-home'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'validation/version-only142.json')
    args = parser.parse_args()
    for key, value in vars(args).items():
        if isinstance(value, Path):
            setattr(args, key, value.resolve())
    need(digest(args.baseline_source) == BASE_SOURCE, 'Wrong baseline source ZIP')
    need(digest(args.baseline_apk) == BASE_APK, 'Wrong baseline APK')
    apk_before = digest(args.apk)
    baseline = read_zip(args.baseline_source, 'StarDroid-1.7.9/')
    prefixes = ('app/', 'native/', 'native-libs/', 'vendor/', 'third_party/', 'patches/', 'scripts/')
    roots = {'CMakeLists.txt', 'build.gradle', 'settings.gradle', 'gradle.properties'}
    production = {n: raw for n, raw in baseline.items() if n.startswith(prefixes) or n in roots}
    current = {p.relative_to(ROOT).as_posix(): p for p in ROOT.rglob('*')
               if p.is_file() and (p.relative_to(ROOT).as_posix().startswith(prefixes)
                                  or p.relative_to(ROOT).as_posix() in roots)}
    need(set(current) == set(production), 'Production source file inventory changed')
    changed_sources = []
    for name, raw in production.items():
        actual = current[name].read_bytes()
        if actual != raw:
            changed_sources.append(name)
            if name == 'app/build.gradle':
                expected = raw.replace(b'versionCode 141', b'versionCode 142').replace(
                    b"versionName '1.7.9'", b"versionName '1.8'")
            elif name == 'app/src/main/AndroidManifest.xml':
                expected = raw.replace(b'android:versionCode="141"', b'android:versionCode="142"').replace(
                    b'android:versionName="1.7.9"', b'android:versionName="1.8"')
            else:
                raise AssertionError('Non-version production change: ' + name)
            need(actual == expected, 'Unexpected version-file edit: ' + name)
        else:
            need(True, 'Unchanged production file')
    need(set(changed_sources) == {'app/build.gradle', 'app/src/main/AndroidManifest.xml'},
         'Expected precisely two version metadata changes')
    historical = {n: raw for n, raw in baseline.items() if n.startswith(('tests/', 'validation/', 'patches/'))}
    for name, raw in historical.items():
        need((ROOT / name).is_file() and (ROOT / name).read_bytes() == raw,
             'Historical evidence changed: ' + name)
    source_hashes = {n: digest(p) for n, p in sorted(current.items())}
    source_hashes['tests/verify_version_only142.py'] = digest(Path(__file__))

    old = {p.relative_to(args.old_classes).as_posix(): p.read_bytes()
           for p in args.old_classes.rglob('*.class')}
    new = {p.relative_to(args.new_classes).as_posix(): p.read_bytes()
           for p in args.new_classes.rglob('*.class')}
    need(set(old) == set(new) and len(old) > 0, 'Compiled Java class inventory changed')
    package = 'org/openbw/androidtest/'
    changed_classes = sorted(n for n in old if old[n] != new[n])
    need(changed_classes == sorted(package + n + '.class'
                                  for n in ('BuildConfig', 'MainActivity', 'AppDiagnostics')),
         'Unexpected changed compiled class')
    allowed_pool = {
        'BuildConfig': {(1, b'1.7.9'): (1, b'1.8'),
                        (3, struct.pack('>I', 141)): (3, struct.pack('>I', 142))},
        'MainActivity': {(1, 'StarDroid · 1.7.9'.encode()): (1, 'StarDroid · 1.8'.encode()),
                         (1, b'StarDroid 1.7.9 Native (141)\n'): (1, b'StarDroid 1.8 Native (142)\n')},
        'AppDiagnostics': {(1, b'1.7.9'): (1, b'1.8')},
    }
    constant_changes = {}
    for name in changed_classes:
        simple = Path(name).stem
        old_header, old_pool, old_body = class_parts(old[name])
        new_header, new_pool, new_body = class_parts(new[name])
        need(old_header == new_header and set(old_pool) == set(new_pool), 'Class structure changed: ' + name)
        differences = {old_pool[i]: new_pool[i] for i in old_pool if old_pool[i] != new_pool[i]}
        need(differences == allowed_pool[simple], 'Non-version constant changed: ' + name)
        constant_changes[name] = len(differences)
        if simple == 'AppDiagnostics':
            need(len(old_body) == len(new_body), 'Diagnostics bytecode size changed')
            positions = [i for i in range(len(old_body)) if old_body[i] != new_body[i]]
            need(len(positions) == 1, 'Unexpected diagnostics instruction changes')
            i = positions[0]
            need(old_body[i-2:i+1] == b'\x11\x00\x8d'
                 and new_body[i-2:i+1] == b'\x11\x00\x8e', 'Expected only sipush141→142')
        else:
            need(old_body == new_body, 'Non-constant compiled code changed: ' + name)
    for name in old:
        if name not in changed_classes:
            need(old[name] == new[name], 'Unexpected compiled class change')
    java = args.java_home / 'bin/java'
    javap = args.java_home / 'bin/javap'
    disassembly = []
    for tree in (args.old_classes, args.new_classes):
        disassembly.append(subprocess.check_output(
            [javap, '-classpath', tree, '-c', '-p', '-constants',
             'org.openbw.androidtest.AppDiagnostics'], text=True))
    expected_disassembly = disassembly[0].replace('// String 1.7.9', '// String 1.8').replace(
        '39: sipush        141', '39: sipush        142')
    need(disassembly[1] == expected_disassembly, 'Diagnostics changes exceed version operands')

    old_apk = read_zip(args.baseline_apk)
    new_apk = read_zip(args.apk)
    need(set(old_apk) == set(new_apk), 'APK entry inventory changed')
    changed_entries = sorted(n for n in old_apk if old_apk[n] != new_apk[n])
    expected_changes = {'AndroidManifest.xml', 'classes.dex', 'META-INF/MANIFEST.MF',
                        'META-INF/OPENBW-T.RSA', 'META-INF/OPENBW-T.SF'}
    need(set(changed_entries) == expected_changes, 'Unexpected APK payload changed')
    for name in old_apk:
        if name not in expected_changes:
            need(old_apk[name] == new_apk[name], 'Unchanged APK entry differs: ' + name)
    for name in old_apk:
        if name.startswith('lib/'):
            source_name = 'native-libs/' + name[4:]
            need(new_apk[name] == production[source_name] == (ROOT / source_name).read_bytes(),
                 'Native library differs from delivered baseline/source/APK')
            raw = new_apk[name]
            need(raw[:6] == b'\x7fELF\x02\x01', 'Invalid ELF64 library')
            machine = struct.unpack_from('<H', raw, 18)[0]
            need(machine == (183 if '/arm64-v8a/' in name else 62), 'ELF ABI mismatch')
            offset = struct.unpack_from('<Q', raw, 32)[0]
            size, count = struct.unpack_from('<HH', raw, 54)
            for i in range(count):
                kind, flags, fileoff, virtual, physical, filesz, memsz, align = struct.unpack_from(
                    '<IIQQQQQQ', raw, offset + i * size)
                if kind == 1:
                    need(align >= 16384 and fileoff % 16384 == virtual % 16384, 'ELF alignment')
    classes_jar = args.new_classes.parent / 'classes.jar'
    need(read_zip(classes_jar) == new, 'D8 input JAR differs from inspected Java classes')
    bt = args.tools / 'android-15'
    with tempfile.TemporaryDirectory(prefix='stardroid-version142-') as temporary:
        subprocess.run([java, '-cp', bt / 'lib/d8.jar', 'com.android.tools.r8.D8',
                        '--release', '--min-api', '26', '--lib', args.tools / 'android-35/android.jar',
                        '--output', temporary, classes_jar], check=True, capture_output=True)
        rebuilt_dex = (Path(temporary) / 'classes.dex').read_bytes()
        need(rebuilt_dex == new_apk['classes.dex'], 'Independent D8 rebuild differs from signed APK')
    env = dict(os.environ, JAVA_HOME=str(args.java_home),
               PATH=str(args.java_home / 'bin') + ':' + os.environ['PATH'])
    signature = subprocess.check_output([bt / 'apksigner', 'verify', '--verbose',
                                         '--print-certs', args.apk], text=True, env=env)
    need(CERT in signature, 'Release signing certificate changed')
    subprocess.run([bt / 'zipalign', '-c', '-P', '16', '4', args.apk], check=True, capture_output=True)
    badging = subprocess.check_output([bt / 'aapt', 'dump', 'badging', args.apk], text=True)
    for text in ("name='org.openbw.androidtest'", "versionCode='142'", "versionName='1.8'",
                 "sdkVersion:'26'", "targetSdkVersion:'35'"):
        need(text in badging, 'Wrong APK metadata: ' + text)
    need(digest(args.apk) == apk_before, 'APK changed during audit')
    need(all(digest(ROOT / n) == h for n, h in source_hashes.items()), 'Source changed during audit')
    report = {
        'passed': True, 'testedBuild': 142, 'versionName': '1.8', 'checks': checks,
        'baselineSourceSha256': BASE_SOURCE, 'baselineApkSha256': BASE_APK,
        'apkSha256': apk_before, 'sourceSha256': source_hashes,
        'productionFilesCompared': len(production), 'changedProductionFiles': sorted(changed_sources),
        'historicalFilesPreserved': len(historical), 'compiledClassesCompared': len(old),
        'changedCompiledClasses': changed_classes, 'constantPoolChanges': constant_changes,
        'diagnosticsInstructionChange': 'Only the inlined displayed versionCode operand sipush141→142.',
        'independentD8RebuildMatchesApk': True,
        'apkEntriesCompared': len(new_apk), 'changedApkEntries': changed_entries,
        'unchangedAssets': sum(n.startswith('assets/') for n in new_apk),
        'unchangedNativeLibraries': sum(n.startswith('lib/') for n in new_apk),
        'nativeSimulationVersion': 140, 'nearbyProtocolBuild': 140,
        'multiplayerProtocolBuild': 88, 'saveSchema': 22,
        'certificateSha256': CERT, 'sixteenKiBAligned': True,
        'physicalAndroidTested': False,
        'scope': 'Version metadata only. Exact delivered baseline source/APK comparison; unchanged production Java/native/assets/resources and historical evidence; compiled changes restricted to generated version constants and their displayed labels; independent D8 output matches signed APK; manifest, established signer, ELF and ZIP alignment checked. No new gameplay, rendering, physical-device or wireless tests.'
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({k: report[k] for k in ('passed', 'checks', 'compiledClassesCompared',
                                          'changedApkEntries', 'apkSha256')}))


if __name__ == '__main__':
    main()
