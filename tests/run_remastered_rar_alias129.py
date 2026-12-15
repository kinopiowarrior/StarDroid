#!/usr/bin/env python3
"""Validate a private54-volume installation through an Android-style app-storage alias."""
from pathlib import Path
import argparse, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda:stream.read(1<<20),b''):h.update(block)
    return h.hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('jdk','volumes','installation','reference','inventory','jni-directory','work'):p.add_argument('--'+name,required=True,type=Path)
    p.add_argument('--report',type=Path,default=ROOT/'validation/remastered-rar-live129.json')
    a=p.parse_args();work=a.work.resolve()
    if work.is_relative_to(ROOT):p.error('Keep private extraction outside the source tree')
    work.mkdir(parents=True,exist_ok=True)
    if (work/'data').exists():p.error('Use a fresh work directory for the transactional import')
    app=ROOT/'app/src/main/java/org/openbw/androidtest'
    java=[app/(n+'.java') for n in ('Hd2SpritePack','RemasteredPack','ZipImportBounds','ArchiveImports','NativeArchive')]+[ROOT/'tests/RemasteredRarAlias129Test.java']
    v=ROOT/'third_party/casclib';plan=json.loads((v/'BUILD.json').read_text())
    sources=set(java+[ROOT/'native/remastered/casc_import.cpp',ROOT/'native/remastered/casc_import.h',ROOT/'tests/remastered_casc_import126.cpp',ROOT/'tests/remastered_pack_validate128.cpp',Path(__file__).resolve(),v/'BUILD.json'])
    sources.update(v/name for name in plan['sources'])
    sources.update((ROOT/'native/remastered').glob('*.h'))
    sources.update((ROOT/'native/archive').glob('*'))
    sources.update(ROOT/name for name in ('third_party/unrar/BUILD.json','patches/native-rar-bounded128.patch','scripts/build_archive.py'))
    sources={s for s in sources if s.is_file()}
    before={str(s.relative_to(ROOT)):sha(s) for s in sorted(sources)}
    library=a.jni_directory/'libstardroid_archive.so';library_hash=sha(library)
    baseline=json.loads((ROOT/'validation/remastered-rar-live128.json').read_text())
    if library_hash!=baseline['nativeLibrarySha256']:raise RuntimeError('Use the unchanged, previously verified native decoder')
    volume_hashes={f'Data.part{i:02}.rar':sha(a.volumes/f'Data.part{i:02}.rar') for i in range(1,55)}
    inventory=json.loads(a.inventory.read_text())['entries'];manifest=work/'input-sha256.tsv'
    manifest.write_text(''.join(f"{e['path']}\t{e['size']}\t{sha(a.installation/e['path'])}\n" for e in inventory))
    classes=work/'classes';classes.mkdir()
    log=[]
    def run(command,timeout=600):
        result=subprocess.run([str(x) for x in command],capture_output=True,text=True,timeout=timeout)
        log.append(result.stdout+result.stderr);(work/'run.log').write_text(''.join(log))
        if result.returncode:raise RuntimeError(''.join(log)[-14000:])
        return result.stdout
    run([a.jdk/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*java])
    tool=work/'casc-import';validator=work/'validate-pack'
    run(['g++','-std=c++17','-O2','-I'+str(v/'src'),*['-D'+x for x in plan['defines']],*[v/n for n in plan['sources']],ROOT/'native/remastered/casc_import.cpp',ROOT/'tests/remastered_casc_import126.cpp','-lz','-o',tool])
    run(['g++','-std=c++17','-O2',ROOT/'tests/remastered_pack_validate128.cpp','-o',validator])
    started=time.monotonic()
    result=run([a.jdk/'bin/java','-Xmx384m','-Djava.library.path='+str(a.jni_directory.resolve()),'-cp',classes,'org.openbw.androidtest.RemasteredRarAlias129Test',a.volumes.resolve(),a.installation.resolve(),manifest,a.reference.resolve(),work,tool,validator],1800)
    summary=json.loads([line[7:] for line in result.splitlines() if line.startswith('RESULT ')][-1]);assert summary['passed']
    if before!={str(s.relative_to(ROOT)):sha(s) for s in sorted(sources)} or library_hash!=sha(library):raise RuntimeError('Import implementation changed during full RAR validation')
    report={**summary,'sourceSha256':before,'nativeLibrarySha256':library_hash,'volumeSha256':volume_hashes,'inputManifestSha256':sha(manifest),'inventorySha256':sha(a.inventory),'hostImportSeconds':round(time.monotonic()-started,2),
        'checks':[line[5:] for line in result.splitlines() if line.startswith('PASS ')],
        'scope':'Trusted Android-style /data/user/0 ancestor alias for BOTH private cache and graphics output; canonical staging verified for metadata and RAR; unchanged native link guard. Actual user54part RAR with download-suffix filenames and shuffled selection, separate build metadata, production Java and native UnRAR decoder, all109 raw-file SHA256 comparisons, production offline CASC extraction, native sprite validator, all4237 final-asset SHA256 comparisons, atomic generation activation, prior-generation retention and temporary cleanup. Host JNI integration; physical Android picker/device performance is not tested.'}
    a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(summary,indent=2));print('Host import seconds:',report['hostImportSeconds'])
if __name__=='__main__':main()
