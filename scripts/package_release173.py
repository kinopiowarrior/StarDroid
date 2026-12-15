#!/usr/bin/env python3
"""Package frozen Java/resources/native libraries and bind the final inputs."""
from pathlib import Path
import hashlib,json,subprocess,sys,zipfile
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def inputs():
    paths={p for folder in ('app','native-libs') for p in (ROOT/folder).rglob('*') if p.is_file()}
    paths.update(ROOT/name for name in ('scripts/package_android_offline.py','scripts/package_release173.py',
                                       'vendor/libsmacker/COPYING','vendor/libsmacker/NOTICE.txt'))
    return {str(p.relative_to(ROOT)):sha(p) for p in sorted(paths)}
def main():
    before=inputs()
    subprocess.run([sys.executable,ROOT/'scripts/package_android_offline.py',
                    '--tools',ROOT/'.tools','--java-home',ROOT/'.tools/jdk-17.0.21+9'],cwd=ROOT,check=True)
    assert inputs()==before,'Package inputs changed during compilation'
    receipt=ROOT/'build-native/offline-apk/package-report.json'
    package=json.loads(receipt.read_text())
    assert package['passed'] and package['versionName']=='1.8.30' and package['versionCode']==173
    unsigned=ROOT/'build-native/offline-apk/aligned-unsigned.apk'
    assert sha(unsigned)==package['apkSha256'],'Unsigned package changed'
    with zipfile.ZipFile(unsigned) as archive:
        names=archive.namelist()
        assert len(names)==len(set(names)),'Duplicate APK payload entry'
        assert all(not Path(n).is_absolute() and '..' not in Path(n).parts for n in names),'Unsafe APK payload path'
        maps={n for n in names if n.lower().endswith(('.scm','.scx'))}
        assert maps=={'assets/native/weave.scx'}, 'Unexpected bundled map payload: '+repr(maps)
        payload={n:{'sha256':hashlib.sha256(archive.read(n)).hexdigest(),'bytes':archive.getinfo(n).file_size} for n in names}
    report={'passed':True,'build':173,'sourceSha256':before,
            'packageReportSha256':sha(receipt),'unsignedApkSha256':package['apkSha256'],
            'bundledMaps':sorted(maps),'inputsStableDuringPackaging':True,'androidLint':False,'unsignedPayload':payload,
            'scope':'Actual Java8 compilation, DEX, resources, native libraries and aligned APK packaging; all inputs hashed before and after.'}
    (ROOT/'validation/android-package173.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'packageInputs':len(before)}))
if __name__=='__main__':main()
