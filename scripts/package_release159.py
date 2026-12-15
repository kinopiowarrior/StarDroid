#!/usr/bin/env python3
"""Package frozen Java/resources/native libraries and bind the final inputs."""
from pathlib import Path
import hashlib,json,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def inputs():
    paths={p for folder in ('app','native-libs') for p in (ROOT/folder).rglob('*') if p.is_file()}
    paths.update(ROOT/name for name in ('scripts/package_android_offline.py','scripts/package_release159.py'))
    return {str(p.relative_to(ROOT)):sha(p) for p in sorted(paths)}
def main():
    before=inputs()
    subprocess.run([sys.executable,ROOT/'scripts/package_android_offline.py',
                    '--tools',ROOT/'.tools','--java-home',ROOT/'.tools/jdk-17.0.21+9'],cwd=ROOT,check=True)
    assert inputs()==before,'Package inputs changed during compilation'
    receipt=ROOT/'build-native/offline-apk/package-report.json'
    package=json.loads(receipt.read_text())
    assert package['passed'] and package['versionName']=='1.8.17' and package['versionCode']==159
    report={'passed':True,'build':159,'sourceSha256':before,
            'packageReportSha256':sha(receipt),'unsignedApkSha256':package['apkSha256'],
            'inputsStableDuringPackaging':True,'androidLint':False,
            'scope':'Actual Java8 compilation, DEX, resources, native libraries and aligned APK packaging; all inputs hashed before and after.'}
    (ROOT/'validation/android-package159.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'packageInputs':len(before)}))
if __name__=='__main__':main()
