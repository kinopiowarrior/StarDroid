#!/usr/bin/env python3
"""Recheck unified file-picker routing/cancellation using real ZIP and native RAR decoding."""
import argparse, hashlib, json, shutil, struct, subprocess, zlib
from pathlib import Path
from run_lobby_ui94 import method
from run_native_rar128 import rar4_files,vint
from run_game_content_import128 import JAVA_NAMES
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'

def rename_fixture(data):
    """Rename existing authored fixture headers only; never encode/compress RAR data."""
    data=bytearray(data)
    def rename(header):return header.replace(b'Maps',b'Data')
    def metadata(header):return rename(header).replace(b'Padding.bin',b'.build.info')
    if data[:7]==b'Rar!\x1a\x07\x00':
        pos=7
        while pos+7<=len(data):
            kind=data[pos+2];flags,size=struct.unpack_from('<HH',data,pos+3)
            if kind==0x7b:break
            assert size>=7 and pos+size<=len(data)
            packed=struct.unpack_from('<I',data,pos+7)[0] if flags&0x8000 else 0
            if kind==0x74:
                length=struct.unpack_from('<H',data,pos+26)[0]
                data[pos+32:pos+32+length]=metadata(bytes(data[pos+32:pos+32+length]))
                struct.pack_into('<H',data,pos,zlib.crc32(data[pos+2:pos+size])&65535)
            pos+=size+packed
    else:
        assert data[:8]==b'Rar!\x1a\x07\x01\x00'
        pos=8
        while pos<len(data):
            size,after=vint(data,pos+4);end=after+size;kind,at=vint(data,after);flags,at=vint(data,at);packed=0
            if flags&1:_,at=vint(data,at)
            if flags&2:packed,at=vint(data,at)
            if kind==2:
                header=rename(bytes(data[after:end]));assert len(header)==end-after
                data[after:end]=header;struct.pack_into('<I',data,pos,zlib.crc32(data[pos+4:end]))
            if kind==5:break # End-of-archive header; volumes may include padding.
            pos=end+packed
    return data

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for n in ['jdk','json-jar','native-library','output']:p.add_argument('--'+n,required=True,type=Path)
    p.add_argument('--report',type=Path,default=ROOT/'validation/game-archive149.json')
    a=p.parse_args();out=a.output.resolve();assert not out.is_relative_to(ROOT)
    out.mkdir(parents=True,exist_ok=True)
    for n in ['work','classes','mutated']:
        shutil.rmtree(out/n,ignore_errors=True);(out/n).mkdir()
    fixtures=ROOT/'tests/fixtures/rar128';manifest=json.loads((fixtures/'manifest.json').read_text())
    for kind in ['rar4','rar5','rar4-solid','rar5-solid','rar4-volume','rar5-volume','rar4-solid-volume','rar5-solid-volume']:
        record=next(x for x in manifest['archives'] if x['name']==kind);dest=out/'mutated'/kind;dest.mkdir()
        for name in record['volumes']:
            raw=(fixtures/name).read_bytes();assert hashlib.sha256(raw).hexdigest()==record['sha256'][name]
            (dest/name).write_bytes(rename_fixture(raw))
    names=JAVA_NAMES+['Hd2SpritePack','CarbotPack141','RemasteredPack','GameArchiveImport145','RemasteredLocales149','InstallationArchive140']
    production=[SRC/(n+'.java') for n in dict.fromkeys(names)]
    activity=(SRC/'MainActivity.java').read_text()
    methods='\n'.join(method(activity,n) for n in ['importContent','installationProgress145','cancellableImportProgress149'])
    harness=out/'GameArchive149Harness.java';harness.write_text((ROOT/'tests/GameArchive149Harness.java.in').read_text().replace('/* METHODS */',methods))
    tracked=production+[SRC/'MainActivity.java',ROOT/'tests/GameArchive149Harness.java.in',Path(__file__),ROOT/'tests/run_lobby_ui94.py',ROOT/'tests/run_native_rar128.py',ROOT/'tests/run_game_content_import128.py']
    tracked += [x for x in fixtures.rglob('*') if x.is_file()]
    tracked += [x for x in (ROOT/'tests/fixtures/content128').rglob('*') if x.is_file()]
    before={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in tracked}
    commands=[
      [a.jdk/'bin/javac','--release','8','-cp',a.json_jar,'-d',out/'classes',*production,harness],
      [a.jdk/'bin/java','-ea','-Xcheck:jni','-Xmx256m','-Djava.library.path='+str(a.native_library.resolve().parent),'-cp',str(out/'classes')+':'+str(a.json_jar.resolve()),'org.openbw.androidtest.GameArchive149Harness',ROOT/'tests/fixtures/content128',out/'mutated',out/'work',ROOT/'app/src/main/assets/missions']]
    log=''
    for command in commands:
        result=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=240)
        log+=result.stdout+result.stderr;(out/'run.log').write_text(log)
        if result.returncode:raise RuntimeError(log[-12000:])
    assert before=={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in tracked}
    result=json.loads(next(x[7:] for x in log.splitlines() if x.startswith('RESULT ')))
    report={**result,'testedBuild':149,'sourceSha256':before,'nativeLibrarySha256':hashlib.sha256(a.native_library.read_bytes()).hexdigest(),'jsonJarSha256':hashlib.sha256(a.json_jar.read_bytes()).hexdigest(),
      'testCases':[x[5:] for x in log.splitlines() if x.startswith('PASS ')],
      'scope':'ActualMainActivity importContent andprogressadapter; production sharedstaging/64-bitcompressedaccounting/autodetection/Remasteredtransaction/ClassicMPQtransaction; realZIP andnativeRAR4/RAR5solid+multipart overunknown-size short-read streams;6GiBsparse expandedinstallation moveswithoutcopy; cap/traversal/cancellation/missingmetadata/companionfailure rollback. CASCdecode andClassiccompanionconversion are author-controlled boundaries, unchangedfrom144; thissuite doesnotclaim a newfullCASC conversion or multiGiBcompressedstream write.',
      'physicalAndroidTested':False}
    a.report.write_text(json.dumps(report,indent=2)+'\n');print(log)
if __name__=='__main__':main()
