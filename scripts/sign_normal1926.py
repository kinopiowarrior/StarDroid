#!/usr/bin/env python3
"""Sign a frozen APK with an external owner key; never copy secrets into the tree."""
from pathlib import Path
import argparse, hashlib, json, os, struct, subprocess, zipfile

ROOT = Path(__file__).resolve().parents[1]
CERT = '40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e'

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--config', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    config_path = args.config.resolve()
    if config_path.is_relative_to(ROOT):
        raise RuntimeError('Keep private signing configuration outside the source tree')
    config = json.loads(config_path.read_text())
    assert config['certificateSha256'] == CERT, 'Unexpected signing identity'
    for name in ('keystore', 'storePasswordFile', 'keyPasswordFile'):
        secret = Path(config[name]).resolve()
        assert secret.is_file() and not secret.is_relative_to(ROOT), 'Keep signing material outside the source tree'
        config[name] = str(secret)
    java = Path(os.environ.get('STARDROID_JAVA_HOME', ROOT / '.tools/jdk-17.0.21+9'))
    certificate = subprocess.run([str(java / 'bin/keytool'), '-exportcert',
        '-keystore', config['keystore'], '-storetype', config['type'], '-alias', config['alias'],
        '-storepass:file', config['storePasswordFile']], check=True, capture_output=True).stdout
    assert hashlib.sha256(certificate).hexdigest() == CERT, 'Owner key does not match StarDroid'
    source = ROOT / 'build-native/offline-apk/aligned-unsigned.apk'
    package = json.loads((ROOT / 'validation/normal1926-android-package.json').read_text())
    assert package['passed'] and package['unsignedApkSha256'] == sha(source)
    current_java = {p.relative_to(ROOT).as_posix(): sha(p)
                    for p in (ROOT / 'app/src/main/java').rglob('*.java')}
    if package['javaSources'] != current_java:
        raise RuntimeError('Android sources changed after compilation. Build the APK again.')
    output = args.output.resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    assert output != source.resolve()
    bt = Path(os.environ.get('STARDROID_ANDROID_TOOLS', ROOT / '.tools')) / 'android-15'
    env = dict(os.environ, JAVA_HOME=str(java), PATH=str(java / 'bin') + os.pathsep + os.environ['PATH'])
    subprocess.run([str(bt / 'apksigner'), 'sign', '--ks', config['keystore'], '--ks-type', config['type'],
                    '--ks-key-alias', config['alias'], '--ks-pass', 'file:' + config['storePasswordFile'],
                    '--key-pass', 'file:' + config['keyPasswordFile'], '--v1-signing-enabled', 'false',
                    '--v2-signing-enabled', 'true', '--v3-signing-enabled', 'true', '--v4-signing-enabled', 'false',
                    '--out', str(output), str(source)], env=env, check=True, capture_output=True)
    verified = subprocess.check_output([str(bt / 'apksigner'), 'verify', '--verbose', '--print-certs', str(output)], env=env, text=True)
    assert 'certificate SHA-256 digest: ' + CERT in verified
    assert 'Verified using v1 scheme (JAR signing): false' in verified
    assert 'Verified using v2 scheme (APK Signature Scheme v2): true' in verified
    assert 'Verified using v3 scheme (APK Signature Scheme v3): true' in verified
    subprocess.run([str(bt / 'zipalign'), '-c', '-P', '16', '4', str(output)], check=True, capture_output=True)
    badging = subprocess.check_output([str(bt / 'aapt'), 'dump', 'badging', str(output)], text=True)
    for expected in ("name='org.openbw.androidtest'", "versionCode='207'", "versionName='1.9.26'", "sdkVersion:'26'", "targetSdkVersion:'35'"):
        assert expected in badging, 'Signed APK manifest mismatch'
    with zipfile.ZipFile(output) as archive:
        assert archive.testzip() is None
        maps = {n for n in archive.namelist() if n.lower().endswith(('.scm', '.scx'))}
        assert maps == {'assets/native/weave.scx'}, 'Signed APK has unexpected bundled maps'
        payload = {n: {'sha256': hashlib.sha256(archive.read(n)).hexdigest(), 'bytes': archive.getinfo(n).file_size} for n in archive.namelist()}
        assert payload == package['unsignedPayload'], 'Signing changed APK payload'
        native = []
        for name in archive.namelist():
            if not name.startswith('lib/') or not name.endswith('.so'):
                continue
            data = archive.read(name)
            assert data[:6] == b'\x7fELF\x02\x01', 'Expected little-endian ELF64'
            phoff = struct.unpack_from('<Q', data, 32)[0]
            entsize, count = struct.unpack_from('<HH', data, 54)
            assert entsize >= 56 and phoff + count * entsize <= len(data)
            loads = 0
            for index in range(count):
                entry = phoff + index * entsize
                if struct.unpack_from('<I', data, entry)[0] != 1:
                    continue
                offset, address = struct.unpack_from('<QQ', data, entry + 8)
                alignment = struct.unpack_from('<Q', data, entry + 48)[0]
                assert alignment >= 16384 and (address - offset) % 16384 == 0, 'Unaligned ELF load segment'
                loads += 1
            assert loads > 0
            native.append(name)
        assert len(native) == 6
    report = {'passed': True, 'build': 207, 'version': '1.9.26', 'versionCode': 207,
              'applicationId': 'org.openbw.androidtest', 'certificateSha256': CERT,
              'v1': False, 'v2': True, 'v3': True, 'alignment16KiB': True, 'elfLoadSegmentAlignment16KiB': True,
              'apkSha256': sha(output), 'apkBytes': output.stat().st_size,
              'bundledMaps': sorted(maps), 'unsignedApkSha256': sha(source), 'payloadUnchanged': True,
              'physicalDeviceTested': False,
              'packageReceiptSha256': sha(ROOT / 'validation/normal1926-android-package.json'),
              'sourceSha256': {'scripts/sign_normal1926.py': sha(Path(__file__))}}
    (ROOT / 'validation/normal1926-signed-package.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report))

if __name__ == '__main__':
    main()
