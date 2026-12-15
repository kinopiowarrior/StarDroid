#!/usr/bin/env python3
"""Revalidate retained UMS behavior on prepared build95 sources.

Historical reports are never overwritten. Supply original archives externally;
all extracted audio, generated scenarios and binaries remain in build-native.
Do not run while production sources or the prepared engine are being changed.
"""
from pathlib import Path
import argparse, concurrent.futures, datetime, hashlib, json, os, re, subprocess, sys, time

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--audio-map',type=Path,required=True)
p.add_argument('--java-home',type=Path,required=True)
p.add_argument('--engine-dir',type=Path,default=root/'native-engine')
p.add_argument('--skip-build',action='store_true')
p.add_argument('--jobs',type=int,default=2)
p.add_argument('--output',type=Path,default=root/'build-native/retained95',help='Fresh binary/log directory for an isolated final run')
a=p.parse_args();stage=a.engine_dir.resolve();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def sources():
    paths=[*sorted((root/'native').rglob('*.h')),*sorted((root/'native').rglob('*.cpp')),
           *sorted(stage.glob('*.h')),*sorted((stage/'ui').glob('*.h')),*sorted((stage/'web').glob('*.h')),
           *sorted((root/'patches').glob('*.patch')),
           *[root/'tests'/('native_'+name+'.cpp')for name in ('ums_labs90','ums_units92','upgrades','cancel_selection92','ums_flow92','ums_integration89','ums_replay95','ums_audio92','ums_vision90','ums_triggers89','ums_mapdata89','replay81','ums_trigger_loader92','audio92')],
           root/'tests/extract_interface46.cpp',root/'tests/create_ums_fixtures89.py',root/'tests/run_ums_integration95.py',root/'tests/run_ums_text90.py',root/'tests/UmsUnitNames92Test.java',root/'tests/UmsText90Test.java',
           root/'tests/classic_commands93.h',Path(__file__),
           *[root/'app/src/main/java/org/openbw/androidtest'/name for name in ('NativeHud.java','NativeArt.java','NativeMapInfo.java','NativeScenarioText.java','NativeCampaign.java','GameLanguage.java')]]
    return {os.path.relpath(path,root):sha(path) for path in paths}
before=sources();historical={p:sha(p)for p in (root/'validation').glob('*.json') if not re.search(r'95(?:-|$)',p.stem)}
inputs={str(a.audio_map.resolve()):sha(a.audio_map)}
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
    item={'name':name,'passed':code==0,'exitCode':code,'seconds':round(time.monotonic()-started,3),'log':name+'.log',
          'results':[line for line in text.splitlines() if line.startswith(('PASS ','RESULT ','FAIL ','LIMIT '))]}
    results.append(item)
    print(('PASS 'if code==0 else 'FAIL ')+name,flush=True)
    if code:print(text[-7000:],flush=True)
    return code==0

native=['ums_labs90','ums_units92','upgrades','cancel_selection92','ums_flow92','ums_integration89','ums_replay95','ums_audio92','ums_vision90','ums_triggers89']
completed=False
try:
    if not a.skip_build:
        if not run('build-smacker',['gcc','-O2','-c',root/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']):raise RuntimeError('Smacker build failed')
        flags=[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(stage/n)for n in ('','ui','web')]]
        def build(name):return run('build-'+name,[*flags,root/('tests/native_'+name+'.cpp'),root/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/name])
        with concurrent.futures.ThreadPoolExecutor(max_workers=max(1,min(2,a.jobs)))as pool:
            built=list(pool.map(build,native))
        if not all(built):raise RuntimeError('Native regression build failed')
        for name,source,extra in [('ums_trigger_loader92','native_ums_trigger_loader92.cpp',['-I'+str(stage)]),('audio92','native_audio92.cpp',['-pthread']),('extract','extract_interface46.cpp',['-I'+str(stage)])]:
            if not run('build-'+name,[os.environ.get('CXX','g++'),'-std=c++17','-O1',*extra,root/'tests'/source,'-o',out/name]):raise RuntimeError(name+' build failed')
    for name in native+['ums_trigger_loader92','audio92','extract']:
        target=out/name;target.chmod(target.stat().st_mode|0o111)
    data=out/'core';data.mkdir(exist_ok=True);available={f.name.casefold():f.resolve() for f in a.data.iterdir() if f.is_file()}
    for name in ['StarDat.mpq','BrooDat.mpq','Patch_rt.mpq','STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq']:
        target=data/name
        if target.is_symlink():target.unlink()
        if not target.exists():target.symlink_to(available[name.casefold()])
    for name in ('stardat.mpq','broodat.mpq','patch_rt.mpq'):inputs[str(available[name])]=sha(available[name])
    for name in ['ums_labs90','ums_units92','cancel_selection92','ums_flow92','ums_vision90','ums_triggers89']:
        run(name,[out/name,data])
    base=root/'app/src/main/assets/native/weave.scx'
    run('upgrade-matrix',[out/'upgrades',data,base,'matrix',1,0,0])
    run('hero-upgrade-matrix',[out/'upgrades',data,base,'matrix',1,0,1])
    run('trigger-loader',[out/'ums_trigger_loader92',data,base])
    run('integration-replay',[sys.executable,root/'tests/run_ums_integration95.py','--data',data,'--exe',out/'ums_integration89','--replay-exe',out/'ums_replay95','--melee-map',base,'--fixture-dir',out/'fixtures','--timeout','900','--output',root/'validation/ums-retained-integration95.json'],timeout=1900)

    # Run the same production Java name methods without invoking historical runners.
    source=root/'app/src/main/java/org/openbw/androidtest';generator=(root/'tests/run_ums_text90.py').read_text()
    scope={'root':root,'src':source,'out':out,'re':re}
    exec(generator[generator.index('def method('):generator.index('files=[src/')],scope)
    jar=root/'build-native/json-20240303.jar';java=a.java_home/'bin/java';javac=a.java_home/'bin/javac'
    files=[source/(n+'.java')for n in ('NativeMapInfo','NativeScenarioText','NativeCampaign','GameLanguage')]+[out/'Text90Harness.java',root/'tests/UmsText90Test.java',root/'tests/UmsUnitNames92Test.java']
    if run('java-names-build',[javac,'-encoding','UTF-8','--release','8','-cp',jar,'-d',out,*files]):
        for name in ['UmsUnitNames92Test','UmsText90Test']:
            run(name,[java,'-cp',str(out)+os.pathsep+str(jar),'org.openbw.androidtest.'+name])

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
    old_unchanged=all(path.exists()and sha(path)==digest for path,digest in historical.items())
    original_unchanged=all(Path(path).exists()and sha(Path(path))==digest for path,digest in inputs.items())
    report={'build':95,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),
            'passed':completed and unchanged and old_unchanged and original_unchanged and all(r['passed']for r in results),
            'complete':completed,'sourcesUnchangedDuringRun':unchanged,'historicalReportsUnchanged':old_unchanged,
            'callerInputsUnchanged':original_unchanged,'physicalAndroidTested':False,'results':results,
            'buildSkipped':a.skip_build,'binarySha256':{name:sha(out/name)for name in native+['ums_trigger_loader92','audio92','extract']if(out/name).is_file()},
            'sourceSha256':before,'callerInputSha256':inputs,
            'scope':'Retained exact bundled labs; all228 unit names and global research/upgrade state; Drone cancellation selection; trigger flow/cursors/vision/counts; fixture integration/save/lockstep; native and explicit classic-wire replay/seek/admission; uploaded-map audio decoder and bounded natural trigger playback.'}
    if not unchanged:report['sourcesAfterSha256']=after
    (root/'validation/ums-retained-regressions95.json').write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit(1)
