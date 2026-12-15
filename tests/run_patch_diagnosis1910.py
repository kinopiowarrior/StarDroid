#!/usr/bin/env python3
"""Check optional patch diagnostics against original, converted and authored data.

Original files stay external. The supplied CASC Classic tree is copied before
production conversion; no caller-owned bytes are changed or included in source.
"""
from pathlib import Path
import argparse, hashlib, json, shutil, subprocess, sys, zipfile

ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
from run_patch_version119 import parse_stream, mpq

NAMES='''ArchiveImports GameImportSource1910 NativeArchive ZipImportBounds ProjectFiles CampaignCatalog CampaignData
CinematicCatalog InterfaceData MissionBundle GameContent ContentImportTransaction
StoryData MusicData NativeData NativeMapArchive NearbyProtocol Hd2SpritePack RemasteredPack CarbotPack141
InstallationArchive140 ClassicImages140 ClassicStrings140 ClassicLayouts140 RemasteredClassic140
RemasteredLocales149 ImportGeneration160 CoreImport175 ImportedDataMove GameDataPatch118 PatchCatalog119 PortText'''.split()

def sha(path):
    digest=hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda:stream.read(1024*1024),b''):digest.update(block)
    return digest.hexdigest()

def manifest(root):
    rows=[(p.relative_to(root).as_posix(),p.stat().st_size,sha(p))
          for p in sorted(root.rglob('*')) if p.is_file()]
    return {'files':len(rows),'bytes':sum(row[1] for row in rows),
            'manifestSha256':hashlib.sha256(json.dumps(rows,separators=(',',':')).encode()).hexdigest()}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--classic',type=Path,required=True,help='Raw classic directory from the real CASC importer')
    parser.add_argument('--patch',type=Path,required=True)
    parser.add_argument('--stardat',type=Path,required=True)
    parser.add_argument('--broodat',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--jdk',type=Path,default=ROOT/'.tools/jdk-17.0.21+9')
    parser.add_argument('--json-jar',type=Path,default=ROOT/'build-native/json-20240303.jar')
    parser.add_argument('--baseline-source',type=Path,default=ROOT.parents[1]/'release199/StarDroid-1.9.9-source.zip')
    args=parser.parse_args();out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    if any(out.iterdir()):raise SystemExit('Output must be empty')
    assert not out.is_relative_to(ROOT),'Keep original derived assets outside the source tree'
    production=[SRC/(name+'.java') for name in NAMES]
    files=production+[ROOT/'native/patch_probe119.h',ROOT/'native/runtime.cpp',ROOT/'tests/native_patch_probe119.cpp',
        ROOT/'tests/PatchDiagnosis1910Harness.java',ROOT/'tests/run_patch_version119.py',
        ROOT/'scripts/rebuild_mission_mpq.py',Path(__file__).resolve()]
    files+=[ROOT/'tests/fixtures/content128'/name for name in ['patch_rt.mpq','StarDat.mpq','BrooDat.mpq']]
    files+=sorted((ROOT/'native-engine').rglob('*.h'))
    before={str(p.relative_to(ROOT)):sha(p) for p in files}
    baseline_sha=sha(args.baseline_source)
    assert baseline_sha=='de9ebffb27b9e230cf0056e74ac01d76bda7ad1e52040c8148c25f4fa0669463','Unexpected published 1.9.9 source archive'
    native_sources={name:value for name,value in before.items() if name.startswith(('native/','native-engine/'))}
    with zipfile.ZipFile(args.baseline_source) as baseline:
        built=json.loads(baseline.read('StarDroid-1.9.9/validation/normal199-android-build.json'))
        assert built['passed'] and built['build']==190 and built['sourceStableDuringBuild']
        for name,value in native_sources.items():
            # Generated headers are sealed in the published compiler input
            # receipt; source-owned native files are also compared byte-for-byte.
            assert built['sourceSha256'][name]==value,'Compiled native input differs from published 1.9.9: '+name
            if name.startswith('native/'):
                assert hashlib.sha256(baseline.read('StarDroid-1.9.9/'+name)).hexdigest()==value,'Native source differs from published 1.9.9: '+name
    caller={str(p.resolve()):sha(p) for p in (args.patch,args.stardat,args.broodat)}
    classic_before=manifest(args.classic)
    steps=[]
    def run(name,command,expected=0):
        result=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=240)
        log=out/(str(len(steps))+'.log');log.write_text(result.stdout+result.stderr)
        if result.returncode!=expected:raise RuntimeError(name+'\n'+log.read_text())
        record={'name':name,'passed':True,'exitCode':result.returncode,'output':result.stdout.strip(),'logSha256':sha(log)}
        steps.append(record);return result.stdout
    probe=out/'probe';classes=out/'classes';classes.mkdir()
    run('compile current bounded native diagnostic',['g++','-std=c++17','-O0','-g0','-I'+str(ROOT/'native-engine'),ROOT/'tests/native_patch_probe119.cpp','-o',probe])
    run('compile production converters, writer and Java diagnostic',[args.jdk/'bin/javac','--release','8','-cp',args.json_jar,'-d',classes,*production,ROOT/'tests/PatchDiagnosis1910Harness.java'])
    # A diagnostic must remain isolated from the live game: its JNI wrapper
    # returns null on reader errors and never calls the global error path.
    runtime=(ROOT/'native/runtime.cpp').read_text()
    start=runtime.index('JNI(patchData119)');end=runtime.index('\nJNI(',start+1)
    wrapper=runtime[start:end]
    assert 'patch_probe119::inspect' in wrapper and 'catch(const std::exception&){return nullptr;}' in wrapper
    assert 'fail(' not in wrapper and 'load(' not in wrapper and 'g_ui' not in wrapper
    classic=out/'classic';shutil.copytree(args.classic,classic)
    converted=out/'converted-core.mpq'
    java=[args.jdk/'bin/java','-Xmx768m','-cp',str(classes)+':'+str(args.json_jar.resolve()),'org.openbw.androidtest.PatchDiagnosis1910Harness']
    generated_output=run('actual official Classic conversion and MPQ writer',java+['convert',classic,converted])
    generated=json.loads(next(line[7:] for line in generated_output.splitlines() if line.startswith('RESULT ')))
    decoded={}
    for name,path in [('original',args.patch),('stardat',args.stardat),('broodat',args.broodat),('converted',converted)]:
        stream=out/(name+'-stream.bin');run('native decode '+name,[probe,path,stream])
        members=parse_stream(stream.read_bytes())
        decoded[name]={'bytes':stream.stat().st_size,'sha256':sha(stream),'members':sum(value is not None for value in members.values())}
    members=parse_stream((out/'original-stream.bin').read_bytes())
    assert members['arr/units.dat']
    changed=bytearray(members['arr/units.dat']);changed[0]^=1;members['arr/units.dat']=bytes(changed)
    modified=out/'modified-valid.mpq';modified.write_bytes(mpq(members))
    fixture=ROOT/'tests/fixtures/content128/patch_rt.mpq'
    rejected=run('source ZIP fixture does not contain patch members',[probe,fixture,out/'fixture-stream.bin'],1)
    assert 'Invalid or unsupported patch archive' in (out/(str(len(steps)-1)+'.log')).read_text()
    empty=out/'empty.mpq';empty.write_bytes(b'')
    result_output=run('Java status classification and probe isolation',java+['classify',probe,out,args.patch,converted,fixture,modified,empty,out/'missing.mpq',out/'changing.mpq'])
    summary=json.loads(next(line[7:] for line in result_output.splitlines() if line.startswith('RESULT ')))
    assert summary['passed']
    assert before=={str(p.relative_to(ROOT)):sha(p) for p in files},'Diagnostic sources changed during validation'
    assert caller=={str(p.resolve()):sha(p) for p in (args.patch,args.stardat,args.broodat)}
    assert classic_before==manifest(args.classic),'Raw Classic inputs changed during conversion'
    report={'passed':True,'version':'1.9.10','sourceSha256':before,'sourceUnchangedDuringRun':True,
        'callerInputsUnchangedDuringRun':True,'originalInputSha256':caller,'classicInputManifest':classic_before,
        'generatedCore':{**generated,'sha256':sha(converted)},'decodedStreams':decoded,'summary':summary,'checks':steps,
        'diagnosticJniIsolatedFromGameError':True,'nativeProductionChanges':False,
        'nativeSourceBaseline':{'publishedSourceSha256':baseline_sha,'filesCompared':len(native_sources),'unchanged':True},
        'physicalAndroidTested':False,
        'scope':'Current Java patch status plus actual bounded native reader; production Classic conversion/validation/MPQ writer on an external official CASC Classic tree; original StarDat/BrooDat/patch, generated core, valid modified content, all three exact source-ZIP authored core fixtures and modified fixture, empty/missing/cancelled/concurrently changed inputs.',
        'limits':['The reporter did not supply their selected file; the matching source-fixture failure does not prove what they imported.',
            'JNI result transport is represented by an out-of-process call to the same native probe; no physical phone UI or import was tested.',
            'Version labels describe decoded data compatibility; they do not establish an exact Windows executable version.']}
    (ROOT/'validation/patch-diagnosis1910.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'generatedCore':generated,'decoded':decoded,'summary':summary}))

if __name__=='__main__':main()
