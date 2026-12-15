#!/usr/bin/env python3
"""Package 1.9's Java-only import gate, retaining the verified engine 174."""
from pathlib import Path
import argparse, hashlib, json, subprocess, sys, zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SOURCE_SHA = '9150a1f4132b623a44b6407d3e5740a0aba78b317112969c35001fc2e45ac255'
BASE_APK_SHA = '59212bbc29dc78950c1bcf033e28e99ea3af4cd75aa2e9e42ae68a7c0c242563'

def digest(data): return hashlib.sha256(data).hexdigest()
def sha(path): return digest(Path(path).read_bytes())

def inputs():
    paths = {p for folder in ('app', 'native-libs') for p in (ROOT / folder).rglob('*') if p.is_file()}
    paths.update(ROOT / name for name in ('scripts/package_android_offline.py', 'scripts/package_release175.py',
        'vendor/libsmacker/COPYING', 'vendor/libsmacker/NOTICE.txt', 'validation/android-build174.json'))
    return {p.relative_to(ROOT).as_posix(): sha(p) for p in sorted(paths)}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--baseline-apk', type=Path, required=True)
    a = parser.parse_args()
    assert sha(a.baseline_source) == BASE_SOURCE_SHA
    assert sha(a.baseline_apk) == BASE_APK_SHA
    native = json.loads((ROOT / 'validation/android-build174.json').read_text())
    assert native['passed'] and native['build'] == 174 and native['sourceStableDuringBuild']
    with zipfile.ZipFile(a.baseline_source) as old, zipfile.ZipFile(a.baseline_apk) as old_apk:
        prefix = 'StarDroid-1.8.31/'
        stable_dirs = ('native/', 'native-libs/', 'vendor/', 'patches/')
        previous_native = {n.removeprefix(prefix) for n in old.namelist()
                           if n.removeprefix(prefix).startswith(stable_dirs) and not n.endswith('/')}
        current_native = {p.relative_to(ROOT).as_posix() for folder in stable_dirs
                          for p in (ROOT / folder).rglob('*') if p.is_file()}
        assert current_native == previous_native, 'Native source inventory changed'
        # No native source, vendor, patch, JNI bridge, or protocol change is
        # admitted by this Java-only package. Existing tests remain evidence for
        # the identical binaries, not a claim to have rerun native tests in 1.9.
        for entry in old.namelist():
            name = entry.removeprefix(prefix)
            if name.startswith(stable_dirs) or name in (
                    'scripts/prepare_native.py', 'validation/android-build174.json',
                    'app/src/main/java/org/openbw/androidtest/NativeBridge.java',
                    'app/src/main/java/org/openbw/androidtest/NearbyProtocol.java',
                    'app/src/main/java/org/openbw/androidtest/RoomProtocol.java'):
                if not name.endswith('/'):
                    assert sha(ROOT / name) == digest(old.read(entry)), 'Native/ABI input changed: ' + name
        for name, expected in native['libraries'].items():
            assert sha(ROOT / name) == expected
            assert digest(old_apk.read('lib/' + name.removeprefix('native-libs/'))) == expected
    before = inputs()
    subprocess.run([sys.executable, ROOT / 'scripts/package_android_offline.py',
        '--tools', ROOT / '.tools', '--java-home', ROOT / '.tools/jdk-17.0.21+9'], cwd=ROOT, check=True)
    assert inputs() == before, 'Package inputs changed during compilation'
    receipt = ROOT / 'build-native/offline-apk/package-report.json'
    package = json.loads(receipt.read_text())
    assert package['passed'] and package['versionName'] == '1.9' and package['versionCode'] == 175
    unsigned = ROOT / 'build-native/offline-apk/aligned-unsigned.apk'
    assert sha(unsigned) == package['apkSha256']
    with zipfile.ZipFile(unsigned) as archive:
        names = archive.namelist()
        assert len(names) == len(set(names))
        assert all(not Path(n).is_absolute() and '..' not in Path(n).parts for n in names)
        maps = {n for n in names if n.lower().endswith(('.scm', '.scx'))}
        assert maps == {'assets/native/weave.scx'}
        payload = {n: {'sha256': digest(archive.read(n)), 'bytes': archive.getinfo(n).file_size} for n in names}
    report = {'passed': True, 'build': 175, 'sourceSha256': before,
        'packageReportSha256': sha(receipt), 'unsignedApkSha256': package['apkSha256'],
        'baselineSourceSha256': BASE_SOURCE_SHA, 'baselineApkSha256': BASE_APK_SHA,
        'nativeBuildReceiptSha256': sha(ROOT / 'validation/android-build174.json'),
        'nativeLibraries': native['libraries'], 'nativeSimulationBuild': 174,
        'nativeLibrariesByteIdenticalTo1831': True, 'nativeSourcesUnchanged': True,
        'bundledMaps': sorted(maps), 'inputsStableDuringPackaging': True,
        'androidLint': False, 'unsignedPayload': payload,
        'scope': 'Actual Java8 compilation, DEX, resources and aligned APK packaging. The six native libraries are byte-identical to 1.8.31; native tests are inherited, not rerun.'}
    (ROOT / 'validation/android-package175.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': True, 'packageInputs': len(before), 'nativeLibrariesUnchanged': True}))

if __name__ == '__main__': main()
