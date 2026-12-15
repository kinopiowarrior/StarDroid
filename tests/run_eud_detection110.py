#!/usr/bin/env python3
"""Verify pre-launch EUD visibility against native admission and an unchanged map pack.

Caller maps and extracted CHKs stay under build-native and are never bundled by
this test. The standalone native helper does not start games or claim gameplay
compatibility.
"""
from pathlib import Path
import argparse, collections, datetime, hashlib, json, os, shutil, subprocess, zipfile

ROOT = Path(__file__).resolve().parents[1]
def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def run(command, **kwargs):
    return subprocess.run([str(x) for x in command], check=True, **kwargs)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--maps-zip',type=Path,required=True)
    parser.add_argument('--extractor',type=Path,required=True)
    parser.add_argument('--java-home',type=Path)
    parser.add_argument('--output',type=Path,default=ROOT/'build-native/detection110')
    parser.add_argument('--additional-map',type=Path,action='append',default=[],help='Additional original or generated map, included in the same source-bound run')
    parser.add_argument('--compile-lock',type=Path,required=True)
    parser.add_argument('--report',type=Path,default=ROOT/'validation/eud-detection110.json')
    args=parser.parse_args(); assert 'ENGINE=110;' in (ROOT/'native/replay.h').read_text(), 'Expected current engine110'; out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    source=ROOT/'app/src/main/java/org/openbw/androidtest/NativeMapInfo.java'
    tracked=[source,ROOT/'native/ums_compat.h',Path(__file__),ROOT/'tests/EudDetection107Test.java',ROOT/'tests/native_eud_detection107.cpp',ROOT/'tests/extract_interface46.cpp']
    ordinary=[ROOT/'app/src/main/assets/native/weave.scx',ROOT/'app/src/main/assets/ums/EclecticDefense_v1.scx']
    tracked+=ordinary+[ROOT/'native/replay.h']
    before={str(p.relative_to(ROOT)):sha(p) for p in tracked}
    input_files=[args.maps_zip.resolve(),args.extractor.resolve(),*[p.resolve() for p in args.additional_map]]
    if len(set(input_files))!=len(input_files):raise RuntimeError('Duplicate additional map/input path')
    input_hashes={str(p):sha(p) for p in input_files}
    # The supplied extractor uses the stable ARCHIVE FILE OUTPUT_FILE interface.
    corpus=[]
    with zipfile.ZipFile(args.maps_zip) as archive:
        names=[n for n in archive.namelist() if n.lower().endswith(('.scx','.scm'))]
        for index,name in enumerate(names):
            data=archive.read(name); dest=out/'maps'/str(index)/Path(name).name
            dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data)
            folder=out/'chk'/str(index);folder.mkdir(parents=True,exist_ok=True)
            result=run([args.extractor.resolve(),dest,'staredit/scenario.chk',folder/'0.bin'],capture_output=True,text=True)
            chk=folder/'0.bin'
            if not chk.is_file():raise RuntimeError('CHK extraction failed: '+name+' '+result.stdout)
            corpus.append({'name':name,'mapPath':str(dest),'mapSha256':sha(dest),'chkPath':str(chk),'chkSha256':sha(chk),'chk':str(chk)})
    pack_count=len(corpus)
    for index,archive in enumerate(args.additional_map):
        archive=archive.resolve()
        folder=out/'additional-chk'/str(index);folder.mkdir(parents=True,exist_ok=True)
        result=run([args.extractor.resolve(),archive,'staredit/scenario.chk',folder/'0.bin'],capture_output=True,text=True)
        chk=folder/'0.bin'
        if not chk.is_file():raise RuntimeError('Additional CHK extraction failed: '+archive.name+' '+result.stdout)
        corpus.append({'name':'Additional map/'+archive.name,'mapPath':str(archive),'mapSha256':sha(archive),'chkPath':str(chk),'chkSha256':sha(chk),'chk':str(chk)})
    if len({row['mapSha256'] for row in corpus})!=len(corpus):raise RuntimeError('Duplicate map payload in supplied corpus')
    for index,archive in enumerate(ordinary):
        folder=out/'bundled-chk'/str(index);folder.mkdir(parents=True,exist_ok=True)
        result=run([args.extractor.resolve(),archive,'staredit/scenario.chk',folder/'0.bin'],capture_output=True,text=True)
        chk=folder/'0.bin'
        if not chk.is_file():raise RuntimeError('Ordinary CHK extraction failed: '+archive.name+' '+result.stdout)
        corpus.append({'name':'Bundled ordinary/'+archive.name,'mapPath':str(archive),'mapSha256':sha(archive),'chkPath':str(chk),'chkSha256':sha(chk),'chk':str(chk)})
    java=args.java_home/'bin/java' if args.java_home else Path(shutil.which('java'))
    javac=args.java_home/'bin/javac' if args.java_home else Path(shutil.which('javac'))
    classes=out/'classes';classes.mkdir(exist_ok=True)
    run([javac,'-encoding','UTF-8','--release','8','-d',classes,source,ROOT/'tests/EudDetection107Test.java'],capture_output=True,text=True)
    result=run([java,'-Xmx512m','-cp',classes,'org.openbw.androidtest.EudDetection107Test',out/'fixtures',*[r['chk'] for r in corpus]],capture_output=True,text=True)
    (out/'java.log').write_text(result.stdout+result.stderr)
    rows=[];checks=None
    for line in result.stdout.splitlines():
        fields=line.split('\t')
        if fields[0]=='PASS': checks=int(fields[1]);continue
        if fields[0] not in ('FIXTURE','CORPUS') or len(fields)!=5:raise RuntimeError('Unexpected Java output: '+line)
        rows.append({'kind':fields[0],'path':fields[1],'usesEud':fields[2]=='1','classificationComplete':fields[3]=='1','showOptions':fields[4]=='1'})
    native=out/'native-eud-detection110'
    cxx=os.environ.get('CXX','c++')
    compile_command=[str(Path(shutil.which(cxx) or cxx).resolve()),'-std=c++17','-O2','-I'+str(ROOT/'native'),str(ROOT/'tests/native_eud_detection107.cpp'),'-o',str(native)]
    native_command=[str(native),*[r['path'] for r in rows]]
    run(['flock',args.compile_lock,*compile_command],capture_output=True,text=True)
    result=run(native_command,capture_output=True,text=True)
    (out/'native.log').write_text(result.stdout+result.stderr)
    native_rows=dict(line.rsplit('\t',1) for line in result.stdout.splitlines())
    for row in rows:
        if row['path'] not in native_rows or (native_rows[row['path']]=='1')!=row['usesEud']:
            raise RuntimeError('Java/native EUD admission mismatch: '+row['path'])
    by_path={row['path']:row for row in rows}
    for row in corpus:
        result=by_path[row.pop('chk')]
        row.update({k:result[k] for k in ('usesEud','classificationComplete','showOptions')})
        row['classification']='detected' if result['usesEud'] else 'ordinary' if result['classificationComplete'] else 'unknown'
        if row['name'].startswith('Bundled ordinary/') and (row['classification']!='ordinary' or row['showOptions']):
            raise RuntimeError('Ordinary bundled map exposed EUD options: '+row['name'])
    fixtures=[{'name':Path(r['path']).stem,'chkPath':r['path'],'chkSha256':sha(r['path']),**{k:r[k] for k in ('usesEud','classificationComplete','showOptions')}} for r in rows if r['kind']=='FIXTURE']
    stable=before=={str(p.relative_to(ROOT)):sha(p) for p in tracked} and input_hashes=={str(p):sha(p) for p in input_files}
    if not stable:raise RuntimeError('Source or input changed during classification')
    report={'build':110,'retainedSuiteBuild':107,'passed':True,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'scope':'Pre-launch EUD options visibility; exact native admission parity; no gameplay or full-playthrough claim','javaAssertions':checks,'nativeParityCases':len(rows),'fixtureCount':len(fixtures),'corpusMaps':len(corpus),'retainedPackMaps':pack_count,'additionalMaps':len(args.additional_map),'bundledOrdinaryMaps':len(ordinary),'bundledOrdinaryAssertions':2*len(ordinary),'classifications':dict(collections.Counter(r['classification'] for r in corpus)),'sourceSha256':before,'inputSha256':input_hashes,'sourcesAndInputsUnchanged':stable,'binary':str(native),'binarySha256':sha(native),'nativeCompileCommand':compile_command,'nativeCommand':native_command,'fixtures':fixtures,'maps':corpus,'limits':['usesEud predicts the current native memory-trigger admission, not universal EUD/extension detection or compatibility.','Protected incomplete/signed/cyclic traversal, unknown active trigger types and nonstandard owners retain access as unknown when no memory signature is detected.','Ordinary map text language remains available through the separate map-info route tested by the UI gate.','Classification does not inspect arbitrary Windows code, reinterpret ignored data as executable triggers, or start a simulation.']}
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps({k:report[k] for k in ('passed','javaAssertions','nativeParityCases','fixtureCount','corpusMaps','classifications')}))

if __name__=='__main__':main()
