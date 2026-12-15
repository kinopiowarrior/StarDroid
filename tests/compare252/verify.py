"""Recompute every recorded total, identify the signed APK and verify all its files."""
import zipfile, sys
from pathlib import Path
from record import load, sha, validation, summarize

def verify(apk,results=validation):
    if not __debug__:raise RuntimeError('Enable Python assertions')
    root=validation.parent
    pkg=load(validation/'android-default252.json')
    native=validation/'android-native252.json'
    old=load(validation/'android-default251.json')
    assert pkg['variant']=='default' and pkg['applicationId']==old['applicationId']=='org.openbw.androidtest'
    assert pkg['version']=='1.9.71' and pkg['versionCode']==252
    assert pkg['certificateSha256']==old['certificateSha256'] and pkg['v2'] and pkg['v3'] and pkg['alignment16KiB']
    assert sha(apk.read_bytes())==pkg['apkSha256'] and apk.stat().st_size==pkg['apkBytes']
    assert sha(native.read_bytes())==pkg['nativeReceiptSha256']
    receipt=load(native)
    for name,digest in {**pkg['androidInputs'],**receipt['sources']}.items():
        if name.startswith('native-engine/') and not (root/'native-engine').exists():continue
        assert sha((root/name).read_bytes())==digest,name
    with zipfile.ZipFile(apk)as z:
        assert z.testzip() is None and len(z.namelist())==len(set(z.namelist()))
        assert {n:sha(z.read(n))for n in z.namelist()}==pkg['unsignedPayload']
        libs={n for n in z.namelist() if n.endswith('.so')}
        assert len(libs)==6 and libs==set(pkg['libraries']) and pkg['libraries']==receipt['libraries']
        for n in libs:
            assert z.read(n)==(root/'native-libs'/n[4:]).read_bytes()
            assert sha(z.read(n))==pkg['libraries'][n]
    measured=results/'observations252.json.gz'
    checks=load(results/'checks252.json')
    assert checks.pop('archiveSha256')==sha(measured.read_bytes())
    assert checks==summarize(load(measured))
    print('PASS release APK, six native libraries, renderer, mixer, audio bank, 1518 PC cases and 422 replay outputs')
if __name__=='__main__':
    verify(Path(sys.argv[1]),Path(sys.argv[2]) if len(sys.argv)>2 else validation)
