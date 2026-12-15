#!/usr/bin/env python3
"""Compile/run actual optional map-audio flow, lifecycle and presenter regressions."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
    files=[p for directory in ('native-engine','native','vendor') for p in (ROOT/directory).rglob('*') if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.cxx','.inc','.ipp','.inl')]
    files += [ROOT/'tests'/n for n in ('retained106_audio_flow.cpp','native_audio_flow102.cpp','create_audio_flow102.py','create_eud_archive101.py','create_ums_fixtures89.py','native_ums_integration89.cpp','AudioFlow102Test.java','audio_web102.cjs')]
    files += [ROOT/'app/src/main/java/org/openbw/androidtest'/ (n+'.java') for n in ('NativeCampaign','NativeMapInfo','NativeScenarioText','GameLanguage')]
    files += [ROOT/'native-engine/web/openbw.js',ROOT/'app/src/main/assets/game/openbw.js',ROOT/'tests/fixtures/audio102/gsm610-original-tone.wav',ROOT/'tests/fixtures/audio102/PROVENANCE.json',ROOT/'scripts/rebuild_mission_mpq.py',Path(__file__)]
    return {p.relative_to(ROOT).as_posix():sha(p)for p in sorted(set(files))}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/json-20240303.jar');p.add_argument('--report',type=Path,default=ROOT/'validation/audio-flow-retained106.json');p.add_argument('--compile-lock',type=Path,required=True);a=p.parse_args()
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);before=sources();steps=[];complete=False;generated={}
    inputs={str((a.data/n).resolve()):sha(a.data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
    jar=a.json_jar.resolve();inputs[str(jar)]=sha(jar)
    binary=out/'native-audio-flow106'
    def run(name,cmd):
        if a.compile_lock and name in ('smacker','compile'):cmd=['flock',a.compile_lock,*cmd]
        result=subprocess.run(list(map(str,cmd)),cwd=ROOT,capture_output=True,text=True,timeout=1200)
        log=out/(name+'.log');log.write_text(result.stdout+result.stderr);print(log.read_text(),end='',flush=True)
        steps.append({'name':name,'command':list(map(str,cmd)),'passed':result.returncode==0,'log':str(log),'logSha256':sha(log),'output':log.read_text().strip()})
        if result.returncode:raise RuntimeError(name+' failed')
    try:
        run('generate',[sys.executable,ROOT/'tests/create_audio_flow102.py',out])
        import importlib.util
        spec=importlib.util.spec_from_file_location('audio_scene102',ROOT/'tests/create_audio_flow102.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
        (out/'audio-positive102.chk').write_bytes(m.make())
        generated={str(f):sha(f)for f in sorted([*out.glob('*.scx'),*out.glob('*.mpq'),out/'audio-positive102.chk'])}
        run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        run('compile',[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/n)for n in ('','ui','web')],ROOT/'tests/retained106_audio_flow.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',binary])
        run('native',[binary,a.data.resolve(),out])
        run('web-audio',['node',ROOT/'tests/audio_web102.cjs',ROOT/'native-engine/web/openbw.js',ROOT/'app/src/main/assets/game/openbw.js'])
        java=out/'java';java.mkdir(exist_ok=True);src=ROOT/'app/src/main/java/org/openbw/androidtest'
        run('javac',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-classpath',jar,'-d',java,*[src/(n+'.java')for n in ('NativeCampaign','NativeMapInfo','NativeScenarioText','GameLanguage')],ROOT/'tests/AudioFlow102Test.java'])
        run('java',[a.java_home/'bin/java','-cp',str(java)+os.pathsep+str(jar),'org.openbw.androidtest.AudioFlow102Test',out/'audio-positive102.chk']);complete=True
    finally:
        stable=before==sources();input_stable=all(sha(p)==h for p,h in inputs.items());generated_stable=bool(generated)and all(sha(p)==h for p,h in generated.items())
        fixture=out/'eud-audio102.scx'
        report={'build':106,'testedBuild':106,'retainedSuiteBuild':102,'passed':complete and stable and input_stable and generated_stable,'complete':complete,'sourcesUnchangedDuringRun':stable,'inputsUnchangedDuringRun':input_stable,'generatedInputsUnchangedDuringRun':generated_stable,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'sourceSha256':before,'inputSha256':inputs,'generatedInputSha256':generated,'binary':str(binary),'binarySha256':sha(binary)if binary.exists()else None,'fixture':str(fixture),'fixtureSha256':sha(fixture)if fixture.exists()else None,'results':steps,'limits':['Actual native decode/mix/resource/runtime and production Java presenter; no physical Android speaker test.','Missing/corrupt unsupported optional recordings are skipped and diagnosed; no replacement audio fabricated.','Negative helper maps are not part of downloadable positive fixtures.']}
        a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return not report['passed']
if __name__=='__main__':raise SystemExit(main())
