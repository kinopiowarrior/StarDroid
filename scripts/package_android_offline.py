#!/usr/bin/env python3
"""Package an unsigned, aligned native APK using an already installed SDK/JDK.

This is the framework-only app's offline alternative to Gradle packaging; it
does not compile native libraries, run Android lint, or sign the result. Rebuild
both native ABIs first after engine changes. Read version and SDK numbers from
app/build.gradle so the manifest and generated BuildConfig cannot drift.

Usage:
  python3 scripts/package_android_offline.py --tools /path/to/android-tools \
      --java-home /path/to/jdk

The tools directory is the layout produced by scripts/build.py: android-35/,
android-15/ (Build Tools 35.0.0), and optionally android-ndk-r27d/. No network
requests or signing credentials are used by this script.
"""
from pathlib import Path
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import zipfile


ROOT = Path(__file__).resolve().parents[1]
NATIVE_ABIS = (('arm64-v8a', 183), ('x86_64', 62))
NATIVE_LIBRARIES = ('libopenbw.so', 'libsmacker.so', 'libstardroid_archive.so')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tools', type=Path,
                        default=Path(os.environ.get('STARDROID_ANDROID_TOOLS',
                                      os.environ.get('OPENBW_ANDROID_TOOLS', ROOT / '.tools'))))
    parser.add_argument('--java-home', type=Path,
                        default=Path(os.environ['JAVA_HOME']) if os.environ.get('JAVA_HOME') else None)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/offline-apk/aligned-unsigned.apk')
    args = parser.parse_args()
    tools = args.tools.resolve()
    bt = tools / 'android-15'
    config = (ROOT / 'app/build.gradle').read_text(encoding='utf-8')

    def setting(name):
        match = re.search(r'\b' + name + r'\s+(\d+)\b', config)
        if not match:
            raise RuntimeError('Missing integer Gradle setting: ' + name)
        return match[1]

    code, minimum, target, compile_sdk = map(setting, ('versionCode', 'minSdk', 'targetSdk', 'compileSdk'))
    version = re.search(r"\bversionName\s+'([^']+)'", config)[1]
    appid = re.search(r"\bapplicationId\s+'([^']+)'", config)[1]
    android = tools / ('android-' + compile_sdk) / 'android.jar'
    java = args.java_home / 'bin/java' if args.java_home else Path(shutil.which('java') or '')
    javac = args.java_home / 'bin/javac' if args.java_home else Path(shutil.which('javac') or '')
    for path in (java, javac, android, bt / 'aapt', bt / 'aapt2', bt / 'lib/d8.jar', bt / 'zipalign'):
        if not path.is_file():
            raise RuntimeError('Required offline build tool is missing: ' + str(path))
    for abi, machine in NATIVE_ABIS:
        for name in NATIVE_LIBRARIES:
            path = ROOT / 'native-libs' / abi / name
            header = path.read_bytes()[:20]
            if (header[:6] != b'\x7fELF\x02\x01' or
                    int.from_bytes(header[18:20], 'little') != machine):
                raise RuntimeError('Expected a 64-bit ' + abi + ' library: ' + str(path))

    build = ROOT / 'build-native/offline-apk'
    build.mkdir(parents=True, exist_ok=True)
    for name in ('compiled', 'generated', 'classes', 'dex'):
        directory = build / name
        shutil.rmtree(directory, ignore_errors=True)
        directory.mkdir()

    def run(*cmd):
        subprocess.run(list(map(str, cmd)), cwd=ROOT, check=True)

    for resource in sorted((ROOT / 'app/src/main/res').rglob('*')):
        if resource.is_file():
            run(bt / 'aapt2', 'compile', '--no-crunch', '-o', build / 'compiled', resource)
    run(bt / 'aapt2', 'link', '-o', build / 'resources.apk', '-I', android,
        '--manifest', ROOT / 'app/src/main/AndroidManifest.xml', '--java', build / 'generated',
        '--auto-add-overlay', '--min-sdk-version', minimum, '--target-sdk-version', target,
        '--version-code', code, '--version-name', version, '--replace-version',
        *sorted((build / 'compiled').glob('*.flat')))
    cfg = build / 'generated' / Path(*appid.split('.')) / 'BuildConfig.java'
    cfg.parent.mkdir(parents=True, exist_ok=True)
    cfg.write_text('package ' + appid + '; public final class BuildConfig {'
        'public static final boolean DEBUG=false;'
        'public static final String APPLICATION_ID=' + json.dumps(appid) + ',BUILD_TYPE="release",'
        'VERSION_NAME=' + json.dumps(version) + ';public static final int VERSION_CODE=' + code + ';}\n',
        encoding='utf-8')
    sources = sorted((ROOT / 'app/src/main/java').rglob('*.java')) + sorted((build / 'generated').rglob('*.java'))
    argfile = build / 'sources.txt'
    argfile.write_text('\n'.join('"' + p.as_posix() + '"' for p in sources), encoding='utf-8')
    run(javac, '-encoding', 'UTF-8', '-source', '8', '-target', '8', '-classpath', android,
        '-d', build / 'classes', '@' + str(argfile))
    with zipfile.ZipFile(build / 'classes.jar', 'w', compression=zipfile.ZIP_DEFLATED) as archive:
        for path in sorted((build / 'classes').rglob('*.class')):
            archive.write(path, path.relative_to(build / 'classes').as_posix())
    run(java, '-cp', bt / 'lib/d8.jar', 'com.android.tools.r8.D8', '--release',
        '--min-api', minimum, '--lib', android, '--output', build / 'dex', build / 'classes.jar')
    unsigned = build / 'unsigned.apk'
    shutil.copyfile(build / 'resources.apk', unsigned)
    packaged = []
    with zipfile.ZipFile(unsigned, 'a') as archive:
        def add(path, name, compression=zipfile.ZIP_DEFLATED):
            archive.write(path, name, compress_type=compression)
            packaged.append({'name': name, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()})
        for path in sorted((build / 'dex').glob('*.dex')):
            add(path, path.name)
        for group in ('native', 'missions', 'ums', 'licenses'):
            for path in sorted((ROOT / 'app/src/main/assets' / group).rglob('*')):
                if path.is_file():
                    add(path, 'assets/' + path.relative_to(ROOT / 'app/src/main/assets').as_posix())
        for name in ('COPYING', 'NOTICE.txt'):
            add(ROOT / 'vendor/libsmacker' / name, 'assets/libsmacker-' + name)
        for abi, _ in NATIVE_ABIS:
            for name in NATIVE_LIBRARIES:
                add(ROOT / 'native-libs' / abi / name, 'lib/' + abi + '/' + name, zipfile.ZIP_STORED)
    output = args.output.resolve()
    if output == unsigned.resolve():
        raise RuntimeError('Aligned output must differ from intermediate unsigned.apk')
    output.parent.mkdir(parents=True, exist_ok=True)
    run(bt / 'zipalign', '-f', '-P', '16', '4', unsigned, output)
    run(bt / 'zipalign', '-c', '-P', '16', '4', output)
    badging = subprocess.check_output([str(bt / 'aapt'), 'dump', 'badging', str(output)], text=True)
    for expected in ("name='" + appid + "'", "versionCode='" + code + "'",
                     "versionName='" + version + "'", "sdkVersion:'" + minimum + "'",
                     "targetSdkVersion:'" + target + "'"):
        if expected not in badging:
            raise RuntimeError('Packaged manifest does not match Gradle: ' + expected)
    with zipfile.ZipFile(output) as archive:
        if archive.testzip() is not None:
            raise RuntimeError('Packaged APK failed ZIP integrity check')
        if not {'AndroidManifest.xml', 'resources.arsc', 'classes.dex'}.issubset(archive.namelist()):
            raise RuntimeError('Packaged APK is missing required Android entries')
        expected_libraries = {'lib/' + abi + '/' + name
                              for abi, _ in NATIVE_ABIS for name in NATIVE_LIBRARIES}
        if {name for name in archive.namelist() if name.startswith('lib/')} != expected_libraries:
            raise RuntimeError('Packaged APK has an incomplete native library inventory')
        for entry in expected_libraries:
            source = ROOT / 'native-libs' / entry.removeprefix('lib/')
            if hashlib.sha256(archive.read(entry)).digest() != hashlib.sha256(source.read_bytes()).digest():
                raise RuntimeError('Packaged native library differs from the built input: ' + entry)
    report = {
        'passed': True, 'signed': False, 'gradle': False, 'androidLint': False,
        'applicationId': appid, 'versionCode': int(code), 'versionName': version,
        'minSdk': int(minimum), 'targetSdk': int(target), 'compileSdk': int(compile_sdk),
        'apkSha256': hashlib.sha256(output.read_bytes()).hexdigest(), 'entries': packaged,
        'manifestBadging': badging,
        'javaSources': {str(path.relative_to(ROOT)): hashlib.sha256(path.read_bytes()).hexdigest()
                        for path in sources if 'build-native' not in path.parts},
    }
    (build / 'package-report.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print('Unsigned aligned APK:', output)
    print('SHA-256:', report['apkSha256'])
    print('Requires signing before installation; Android lint was not run.')


if __name__ == '__main__':
    main()
