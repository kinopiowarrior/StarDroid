#!/usr/bin/env python3
"""Exercise production patch detection with private historical MPQs and repacking.

Inputs remain caller-owned. Generated MPQs contain copied gameplay bytes and stay
in build-native only; no game files are embedded in this test or source ZIP.
"""
from pathlib import Path
import argparse, datetime, hashlib, json, re, shutil, struct, subprocess, sys, zipfile
from run_cjk_ui116 import method

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
sys.path.insert(0,str(ROOT/'scripts'))
from rebuild_mission_mpq import cipher,hash_name

def sha(path):
    h=hashlib.sha256()
    with Path(path).open('rb') as stream:
        for data in iter(lambda:stream.read(1024*1024),b''):h.update(data)
    return h.hexdigest()

def parse_stream(data):
    assert data[:8]==b'SDP119\0\1'
    result={};offset=8
    while offset<len(data):
        count=struct.unpack_from('<I',data,offset)[0];offset+=4
        name=data[offset:offset+count].decode('ascii');offset+=count
        count=struct.unpack_from('<I',data,offset)[0];offset+=4
        assert name not in result
        if count==0xffffffff:result[name]=None
        else:
            result[name]=data[offset:offset+count];offset+=count
            assert len(result[name])==count
    assert len(result)==29 and offset==len(data)
    return result

def mpq(members):
    # Independent standard single-unit MPQ writer. Members may be stored in any
    # order; the production decoder, not this writer, creates the fingerprint.
    values=[(n,b) for n,b in members.items() if b is not None]
    assert values
    count=1
    while count<len(values)*2:count*=2
    hashes=bytearray(b'\xff'*(16*count));blocks=bytearray();payload=bytearray()
    for i,(name,data) in enumerate(values):
        slot=hash_name(name,0)%count
        while struct.unpack_from('<I',hashes,slot*16+12)[0]!=0xffffffff:slot=(slot+1)%count
        struct.pack_into('<IIHHI',hashes,slot*16,hash_name(name,1),hash_name(name,2),0,0,i)
        blocks.extend(struct.pack('<IIII',32+len(payload),len(data),len(data),0x81000000))
        payload.extend(data)
    ht=32+len(payload);bt=ht+len(hashes);length=bt+len(blocks)
    header=struct.pack('<4sIIHHIIII',b'MPQ\x1a',32,length,0,3,ht,bt,count,len(values))
    return header+payload+cipher(hashes,hash_name('(hash table)',3),True)+cipher(blocks,hash_name('(block table)',3),True)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--supplied',type=Path,required=True)
    p.add_argument('--corpus-manifest',type=Path,required=True,help='TSV: path, provenance version, SHA256, expected archive label, decoded fingerprint')
    p.add_argument('--java-home',type=Path,required=True)
    p.add_argument('--native-engine',type=Path,default=ROOT/'native-engine')
    p.add_argument('--compiler',type=Path,default=Path(shutil.which('g++')))
    p.add_argument('--baseline-source',type=Path)
    p.add_argument('--report',type=Path,default=ROOT/'validation/patch-version119.json')
    args=p.parse_args();out=ROOT/'build-native/patch-version119';out.mkdir(parents=True,exist_ok=True)
    fixture=out/'fixtures';shutil.rmtree(fixture,ignore_errors=True);fixture.mkdir()
    install=out/'installed';shutil.rmtree(install,ignore_errors=True)
    classes=out/'classes';shutil.rmtree(classes,ignore_errors=True);classes.mkdir()
    tracked=[SRC/'GameDataPatch118.java',SRC/'PatchCatalog119.java',SRC/'MainActivity.java',SRC/'PortText.java',SRC/'NativeBridge.java',
             ROOT/'native/patch_probe119.h',ROOT/'native/runtime.cpp',ROOT/'tests/native_patch_probe119.cpp',
             ROOT/'tests/PatchVersion119Test.java.in',ROOT/'app/src/main/assets/native/ui-languages.tsv',
             ROOT/'tests/run_cjk_ui116.py',ROOT/'scripts/rebuild_mission_mpq.py',
             ROOT/'tests/patch-version119-reference.json',ROOT/'tests/patch-probe119-schema.json',
             ROOT/'scripts/generate_patch_catalog119.py',ROOT/'tests/reconstruct_patch_probe119.py',
             ROOT/'scripts/bnupdate_delta119.py',ROOT/'tests/create_ums_fixtures89.py',Path(__file__)]
    before={str(path.relative_to(ROOT)):sha(path) for path in tracked}
    java=args.java_home/'bin/java';javac=args.java_home/'bin/javac'
    rows=[line.split('\t') for line in args.corpus_manifest.read_text().splitlines() if line and not line.startswith('#')]
    assert rows and all(len(row)==5 for row in rows)
    for row in rows:assert sha(row[0])==row[2],row[1]
    inputs=[args.supplied,args.corpus_manifest,java,javac,args.compiler,*[Path(row[0]) for row in rows],*sorted(args.native_engine.rglob('*.h'))]
    if args.baseline_source:inputs.append(args.baseline_source)
    input_before={str(path.resolve()):sha(path) for path in inputs}
    steps=[]
    def run(command,timeout=180):
        command=list(map(str,command));process=subprocess.run(command,cwd=ROOT,text=True,capture_output=True,timeout=timeout)
        log=out/('step-'+str(len(steps))+'.log');log.write_text(process.stdout+process.stderr)
        steps.append(dict(command=command,exitCode=process.returncode,logSha256=sha(log)))
        if process.returncode:raise RuntimeError(log.read_text())
        return process.stdout
    run([sys.executable,ROOT/'scripts/generate_patch_catalog119.py','--check'])
    references=json.loads((ROOT/'tests/patch-version119-reference.json').read_text())
    schema=json.loads((ROOT/'tests/patch-probe119-schema.json').read_text())
    assert len(rows)==len(references['references'])
    probe=out/'native-patch-probe119'
    run([args.compiler,'-std=c++17','-O0','-g0','-I'+str(args.native_engine),ROOT/'tests/native_patch_probe119.cpp','-o',probe])
    stream=out/'supplied-content.bin';run([probe,args.supplied,stream]);members=parse_stream(stream.read_bytes())
    assert list(members)==schema['names'] and len(members)==schema['entryCount']
    (fixture/'repacked.mpq').write_bytes(mpq(members))
    (fixture/'reordered.mpq').write_bytes(mpq(dict(reversed(list(members.items())))))
    (fixture/'prefixed.mpq').write_bytes(b'Unrelated aligned launcher prefix\0'.ljust(512,b'\0')+mpq(members))
    translated=dict(members);translated['rez/stat_txt.tbl']='Independent translated UI fixture — 日本語\0'.encode('utf-8')
    (fixture/'translated.mpq').write_bytes(mpq(translated))
    changed=dict(members);assert changed['arr/units.dat'];raw=bytearray(changed['arr/units.dat']);raw[0]^=1;changed['arr/units.dat']=bytes(raw)
    (fixture/'modified.mpq').write_bytes(mpq(changed))
    (fixture/'no-members.mpq').write_bytes(mpq({'readme.txt':b'No patch gameplay members'}))
    # Independent expected output confirms canonical ordering and missing values.
    expected=bytearray(b'SDP119\0\1')
    for name,data in members.items():
        encoded=name.encode('ascii');expected.extend(struct.pack('<I',len(encoded)));expected.extend(encoded)
        expected.extend(struct.pack('<I',0xffffffff if data is None else len(data)))
        if data is not None:expected.extend(data)
    assert bytes(expected)==stream.read_bytes()
    expected_hash=sha(stream)
    for name in ('repacked','reordered','prefixed','translated'):
        decoded=out/(name+'-content.bin');run([probe,fixture/(name+'.mpq'),decoded])
        if name=='translated':
            translated_decoded=parse_stream(decoded.read_bytes())
            assert list(translated_decoded.items())[:14]==list(members.items())[:14]
            assert sha(decoded)!=expected_hash
        else:assert sha(decoded)==expected_hash,name
    baseline=None
    if args.baseline_source:
        old=out/'baseline';old.mkdir(exist_ok=True)
        with zipfile.ZipFile(args.baseline_source) as archive:
            name=next(n for n in archive.namelist() if n.endswith('/GameDataPatch118.java'))
            (old/'GameDataPatch118.java').write_bytes(archive.read(name))
        (old/'BaselineCheck.java').write_text('package org.openbw.androidtest; import java.io.*; final class PortText {static String text(String s){return s;}} public class BaselineCheck {public static void main(String[]a){GameDataPatch118.Result r=GameDataPatch118.inspectArchive(new File(a[0]));if(r.state!=GameDataPatch118.State.UNKNOWN)throw new AssertionError(r.state);System.out.println("REPRODUCED: original build118 reports Unknown for supplied patch");}}')
        run([javac,'--release','8','-d',old,old/'GameDataPatch118.java',old/'BaselineCheck.java'])
        baseline=run([java,'-cp',old,'org.openbw.androidtest.BaselineCheck',args.supplied]).strip()
    activity=(SRC/'MainActivity.java').read_text()
    home=method(activity,'showHome')
    assert home.index('BuildConfig.VERSION_NAME') < home.index('Return to main menu') < home.index('Check for updates') < home.index('showPatchVersion118(panel);')
    assert 'optionsVisible = true;' in method(activity,'stopGame')
    assert 'optionsVisible = false;' in method(activity,'startTitle')
    generated=out/'PatchVersion119Test.java'
    generated.write_text((ROOT/'tests/PatchVersion119Test.java.in').read_text().replace('@@ACTIVITY@@',method(activity,'showPatchVersion118')))
    run([javac,'--release','8','-encoding','UTF-8','-d',classes,SRC/'GameDataPatch118.java',SRC/'PatchCatalog119.java',SRC/'PortText.java',generated])
    result=run([java,'-cp',classes,'org.openbw.androidtest.PatchVersion119Test',args.supplied,fixture,install,
                ROOT/'app/src/main/assets/native/ui-languages.tsv',probe,out,args.corpus_manifest],timeout=300)
    print(baseline or '',flush=True)
    summary=json.loads(re.search(r'RESULT (\{.*\})',result)[1]);print(json.dumps(summary,ensure_ascii=False))
    after={str(path.relative_to(ROOT)):sha(path) for path in tracked}
    stable=all(sha(Path(path))==digest for path,digest in input_before.items())
    report=dict(build=119,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=before==after and stable and summary['passed'],
                sourceUnchangedDuringRun=before==after,callerInputsUnchangedDuringRun=stable,sourceSha256=before,inputSha256=input_before,
                generatedAdapterSha256={str(generated.resolve()):sha(generated)},
                executableSha256={str(path.resolve()):sha(path) for path in [probe,*sorted(classes.rglob('*.class'))]},
                fixtureSha256={str(path.resolve()):sha(path) for path in sorted(fixture.glob('*.mpq'))},
                summary=summary,baselineReproduction=baseline,suppliedContentSha256=expected_hash,
                catalogReferenceCases=len(references['references']),distinctReferenceVersions=sorted({row['version'] for row in references['references']}),
                catalogRegenerationVerified=True,probeSchemaVerified=True,
                historicalArchives=[dict(version=row[1],archiveSha256=row[2],expectedArchiveLabel=row[3],dataSha256=row[4]) for row in rows],steps=steps,
                scope='Production Java detector + actual C++ content reader; real caller archive, independently sourced historical archives, repacking/order/prefix/localized-text variants, modified gameplay, same-size/same-mtime and concurrent edits, bounds/cancellation and actual App Options method with host view/executor doubles in nine UI languages. JNI bridge is doubled by invoking the same native reader out-of-process. No physical Android rendering, complete all-member equivalence, or exact Windows executable-version claim.')
    args.report.parent.mkdir(exist_ok=True,parents=True);args.report.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
    assert report['passed']

if __name__=='__main__':main()
