#!/usr/bin/env python3
"""Revalidate retained UMS behavior on prepared build102 sources.

Historical reports are never overwritten. Optional original audio maps stay external;
all extracted audio, generated scenarios and binaries remain in build-native.
Do not run while production sources or the prepared engine are being changed.
"""
from pathlib import Path
import argparse, concurrent.futures, datetime, hashlib, json, os, re, subprocess, sys, time

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--audio-map',type=Path,help='Optional original24-OGG Lurker map; absent audio checks are explicitly not run')
p.add_argument('--java-home',type=Path,required=True)
p.add_argument('--engine-dir',type=Path,default=root/'native-engine')
p.add_argument('--skip-build',action='store_true')
p.add_argument('--jobs',type=int,default=1)
p.add_argument('--output',type=Path,default=root/'build-native/retained102',help='Fresh binary/log directory for an isolated final run')
a=p.parse_args();a.java_home=a.java_home.resolve();a.data=a.data.resolve();stage=a.engine_dir.resolve();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def sources():
    paths=[*sorted((root/'native').rglob('*.h')),*sorted((root/'native').rglob('*.cpp')),
           *sorted(stage.glob('*.h')),*sorted((stage/'ui').glob('*.h')),*sorted((stage/'web').glob('*.h')),
           *sorted((root/'patches').glob('*.patch')),
           *[root/'tests'/('native_'+name+'.cpp')for name in ('ums_labs90','ums_units92','upgrades','cancel_selection92','ums_flow92','ums_integration89','ums_replay95','ums_vision90','ums_triggers89','ums_mapdata89','replay81','ums_trigger_loader92','audio92')],
           root/'tests/extract_interface46.cpp',root/'tests/create_ums_fixtures89.py',root/'tests/run_ums_integration95.py',root/'tests/run_ums_text90.py',root/'tests/UmsUnitNames92Test.java',root/'tests/UmsText90Test.java',
           root/'tests/classic_commands93.h',root/'tests/eud_classification95.py',root/'tests/run_retained_regressions95.py',Path(__file__),
           *sorted((root/'vendor').rglob('*.h')),*sorted((root/'vendor').rglob('*.c')),
           *[root/'app/src/main/java/org/openbw/androidtest'/name for name in ('NativeHud.java','NativeArt.java','NativeMapInfo.java','NativeScenarioText.java','NativeCampaign.java','GameLanguage.java')]]
    # Retained fixtures include earlier native test helpers. Record the exact
    # transitive source bytes without rewriting or invoking historical runners.
    pending=list(paths);tracked=set()
    while pending:
        path=pending.pop().resolve()
        if path in tracked:continue
        tracked.add(path)
        if path.suffix not in ('.cpp','.h','.c'):continue
        for include in re.findall(r'^\s*#\s*include\s*"([^"]+)"',path.read_text(errors='replace'),re.M):
            for directory in (path.parent,stage,stage/'ui',stage/'web'):
                candidate=(directory/include).resolve()
                if candidate.is_file():pending.append(candidate);break
    return {os.path.relpath(path,root):sha(path) for path in sorted(tracked)}
before=sources()
available={f.name.casefold():f.resolve() for f in a.data.iterdir() if f.is_file()}
base=root/'app/src/main/assets/native/weave.scx'
jar=root/'build-native/json-20240303.jar'
input_paths=[available[name]for name in ('stardat.mpq','broodat.mpq','patch_rt.mpq')]+[
    base,jar,root/'app/src/main/assets/ums/StarDroid_UmsNamesTextCarrierLab.scx',
    root/'app/src/main/assets/ums/StarDroid_UmsLightsStackingLab.scx']
if a.audio_map:input_paths.append(a.audio_map.resolve())
# Capture caller and bundled input identities before the first compiler starts.
inputs={str(path.resolve()):sha(path) for path in input_paths}
results=[]
def run(name,cmd,timeout=900,quiet=False):
    started=time.monotonic()
    try:
        executable=Path(cmd[0])
        if executable.is_file() and not os.access(executable,os.X_OK):executable.chmod(executable.stat().st_mode|0o111)
        result=subprocess.run(list(map(str,cmd)),cwd=root,capture_output=True,text=True,timeout=timeout)
        code=result.returncode;text=result.stdout+result.stderr
    except subprocess.TimeoutExpired as exc:
        code=-1;text=(exc.stdout or b'').decode(errors='replace') if isinstance(exc.stdout,bytes) else (exc.stdout or '')
        text+='\nTIMEOUT\n'
    (out/(name+'.log')).write_text(text)
    item={'name':name,'passed':code==0,'exitCode':code,'seconds':round(time.monotonic()-started,3),'command':list(map(str,cmd)),'log':str(out/(name+'.log')),'logSha256':sha(out/(name+'.log')),
          'results':[line for line in text.splitlines() if line.startswith(('PASS ','RESULT ','FAIL ','LIMIT '))]}
    results.append(item)
    print(('PASS 'if code==0 else 'FAIL ')+name,flush=True)
    if code:print(text[-7000:],flush=True)
    return code==0

native=['ums_labs90','ums_units92','upgrades','cancel_selection92','ums_flow92','ums_integration89','ums_replay95','ums_vision90','ums_triggers89']
if a.audio_map:native.append('ums_audio92')
completed=False
try:
    binary_receipt=out/'binary-inputs102.json'
    if a.skip_build:
        if not binary_receipt.is_file():raise RuntimeError('No recorded build inputs: omit --skip-build')
        recorded=json.loads(binary_receipt.read_text())
        if recorded['sourceSha256']!=before:raise RuntimeError('Source changed since recorded build: omit --skip-build')
        if any(not (out/name).is_file() or sha(out/name)!=digest for name,digest in recorded['binarySha256'].items()):raise RuntimeError('Recorded binary changed: omit --skip-build')
    if not a.skip_build:
        if not run('build-smacker',['gcc','-O2','-c',root/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']):raise RuntimeError('Smacker build failed')
        flags=[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(stage/n)for n in ('','ui','web')]]
        def build(name):return run('build-'+name,[*flags,root/('tests/native_'+name+'.cpp'),root/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/name])
        with concurrent.futures.ThreadPoolExecutor(max_workers=max(1,min(2,a.jobs)))as pool:
            built=list(pool.map(build,native))
        if not all(built):raise RuntimeError('Native regression build failed')
        for name,source,extra in [('ums_trigger_loader92','native_ums_trigger_loader92.cpp',['-I'+str(stage)]),('audio92','native_audio92.cpp',['-pthread']),('extract','extract_interface46.cpp',['-I'+str(stage)])]:
            if not run('build-'+name,[os.environ.get('CXX','g++'),'-std=c++17','-O1',*extra,root/'tests'/source,'-o',out/name]):raise RuntimeError(name+' build failed')
    if not a.skip_build:
        if before!=sources():raise RuntimeError('Sources changed during build; rerun after production freeze')
        binary_receipt.write_text(json.dumps({'build':102,'sourceSha256':before,'binarySha256':{name:sha(out/name) for name in native+['ums_trigger_loader92','audio92','extract']}},indent=2)+'\n')
    for name in native+['ums_trigger_loader92','audio92','extract']:
        target=out/name;target.chmod(target.stat().st_mode|0o111)
    data=out/'core';data.mkdir(exist_ok=True)
    for name in ['StarDat.mpq','BrooDat.mpq','Patch_rt.mpq','STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq']:
        target=data/name
        if target.is_symlink():target.unlink()
        if not target.exists():target.symlink_to(available[name.casefold()])
    for name in ['ums_labs90','ums_units92','cancel_selection92','ums_flow92','ums_vision90','ums_triggers89']:
        run(name,[out/name,data])
    run('upgrade-matrix',[out/'upgrades',data,base,'matrix',1,0,0])
    run('hero-upgrade-matrix',[out/'upgrades',data,base,'matrix',1,0,1])
    run('trigger-loader',[out/'ums_trigger_loader92',data,base])
    integration_ok=run('integration-replay',[sys.executable,root/'tests/run_ums_integration95.py','--data',data,'--exe',out/'ums_integration89','--replay-exe',out/'ums_replay95','--melee-map',base,'--fixture-dir',out/'fixtures','--timeout','900','--output',root/'validation/ums-retained-integration102.json'],timeout=1900)

    # This is a fresh invocation against the102 binaries hashed by both runners.
    # Add explicit wrapper provenance without relabeling any historical receipt.
    integration_report=root/'validation/ums-retained-integration102.json'
    if integration_ok and integration_report.is_file():
        integration=json.loads(integration_report.read_text())
        integration['build']=102;integration['retainedRunnerBuild']=95
        integration['limitations']=[line.replace('checked separately in eud-maps95','checked separately in the current102 EUD corpus receipts') for line in integration.get('limitations',[])]
        integration_report.write_text(json.dumps(integration,indent=2)+'\n')

    # Run the same production Java name methods without invoking historical runners.
    source=root/'app/src/main/java/org/openbw/androidtest';generator=(root/'tests/run_ums_text90.py').read_text()
    scope={'root':root,'src':source,'out':out,'re':re}
    exec(generator[generator.index('def method('):generator.index('files=[src/')],scope)
    java=a.java_home/'bin/java';javac=a.java_home/'bin/javac'
    files=[source/(n+'.java')for n in ('NativeMapInfo','NativeScenarioText','NativeCampaign','GameLanguage')]+[out/'Text90Harness.java',root/'tests/UmsText90Test.java',root/'tests/UmsUnitNames92Test.java']
    if run('java-names-build',[javac,'-encoding','UTF-8','--release','8','-cp',jar,'-d',out,*files]):
        for name in ['UmsUnitNames92Test','UmsText90Test']:
            run(name,[java,'-cp',str(out)+os.pathsep+str(jar),'org.openbw.androidtest.'+name])

    if a.audio_map:
        extract=out/'extract'
        if not run('audio-listfile',[extract,a.audio_map.resolve(),'(listfile)',out/'listfile.txt']):raise RuntimeError('Cannot read map audio list')
        clips=[]
        for index,name in enumerate((out/'listfile.txt').read_text().splitlines()):
            if not name.lower().endswith('.ogg'):continue
            target=out/('audio-'+str(index)+'.ogg')
            if not run('extract-audio-'+str(index),[extract,a.audio_map.resolve(),name,target]):raise RuntimeError('Cannot extract caller audio')
            clips.append(target)
        if len(clips)!=24:raise RuntimeError('Unexpected Lurker Defense recording count')
        run('audio-decoder',[out/'audio92',*clips])
        run('audio-runtime',[out/'ums_audio92',data,a.audio_map.resolve()],timeout=900)
    completed=True
finally:
    after=sources();unchanged=before==after
    original_unchanged=all(Path(path).exists()and sha(Path(path))==digest for path,digest in inputs.items())
    report={'build':102,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),
            'passed':completed and unchanged and original_unchanged and all(r['passed']for r in results),
            'complete':completed,'sourcesUnchangedDuringRun':unchanged,'historicalRunnersUnchanged':before['tests/run_retained_regressions95.py']==after['tests/run_retained_regressions95.py'],
            'callerInputsUnchanged':original_unchanged,'physicalAndroidTested':False,'results':results,
            'buildSkipped':a.skip_build,'outputDirectory':str(out),'binarySha256':{name:sha(out/name)for name in native+['ums_trigger_loader92','audio92','extract']if(out/name).is_file()},
            'sourceSha256':before,'callerInputSha256':inputs,
            'audioChecksRun':bool(a.audio_map),'scope':'Retained exact bundled labs; all228 unit names and global research/upgrade state; Drone cancellation selection; trigger flow/cursors/vision/counts; fixture integration/save/lockstep; native and explicit classic-wire replay/seek/admission; uploaded-map audio checks only when an original audio-map argument is provided.'}
    if not unchanged:report['sourcesAfterSha256']=after
    (root/'validation/ums-retained-regressions102.json').write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit(1)
