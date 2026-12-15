#!/usr/bin/env python3
"""Native callbacks, authored EUD fixture, recording/seek, and Android scheduler."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,subprocess

ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def sources():
    files=list((ROOT/'native-engine').rglob('*.h'))+list((ROOT/'native').rglob('*.h'))+list((ROOT/'native').rglob('*.cpp'))
    files+=list((ROOT/'vendor/libsmacker').glob('*.c'))+list((ROOT/'vendor/libsmacker').glob('*.h'))
    files+=[ROOT/'tests'/n for n in ('native_eud_replay100.cpp','native_eud_camera95.cpp','native_ums_integration89.cpp',
            'create_eud_replay100.py','create_eud_save95.py','create_ums_fixtures89.py','ReplayPacing100Test.java','run_replay_controls_ui100.py')]
    files+=[ROOT/'app/src/main/java/org/openbw/androidtest'/n for n in ('NativeSurface.java','MatchSetup.java','GamePacing97.java','ReplayPacing100.java')]
    files+=[Path(__file__)]
    return {p.relative_to(ROOT).as_posix():sha(p)for p in sorted(set(files))}

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True)
    p.add_argument('--build',type=int,default=102)
    p.add_argument('--java-home',type=Path,required=True);p.add_argument('--android-jar',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/eud-replay102.json')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);binary=out/'native-eud-replay102';fixture=out/'eud-replay-controls100.scx'
    source=ROOT/'app/src/main/java/org/openbw/androidtest';before=sources();steps=[];complete=False
    inputs={str((a.data/n).resolve()):sha(a.data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
    inputs[str(a.android_jar.resolve())]=sha(a.android_jar)
    def run(name,command):
        command=list(map(str,command));result=subprocess.run(command,cwd=ROOT,capture_output=True,text=True,timeout=1200)
        log=out/(name+'.log');log.write_text(result.stdout+result.stderr)
        steps.append(dict(name=name,passed=result.returncode==0,command=command,log=str(log),logSha256=sha(log),output=log.read_text().strip()))
        print(log.read_text(),end='',flush=True)
        if result.returncode:raise RuntimeError(name+' failed')
    try:
        run('generate',['python3',ROOT/'tests/create_eud_replay100.py',fixture])
        run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        run('compile',[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-rdynamic','-pthread',
            '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
            *['-I'+str(ROOT/'native-engine'/n)for n in ('','ui','web')],ROOT/'tests/native_eud_replay100.cpp',
            ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',binary])
        run('native',[binary,a.data.resolve(),fixture])
        (out/'java').mkdir(exist_ok=True)
        run('java-compile',[a.java_home/'bin/javac','-cp',a.android_jar,'-d',out/'java',
             *[source/n for n in ('MatchSetup.java','GamePacing97.java','ReplayPacing100.java')],ROOT/'tests/ReplayPacing100Test.java'])
        run('java',[a.java_home/'bin/java','-cp',out/'java','org.openbw.androidtest.ReplayPacing100Test'])
        run('ui-controls',['python3',ROOT/'tests/run_replay_controls_ui100.py','--java-home',a.java_home,'--android-jar',a.android_jar,'--output',out/'ui','--report',out/'replay-controls-ui102.json','--build',a.build]);complete=True
    finally:
        stable=before==sources();input_stable=all(sha(path)==digest for path,digest in inputs.items())
        report=dict(build=a.build,passed=complete and stable and input_stable,complete=complete,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
            sourcesUnchangedDuringRun=stable,inputsUnchangedDuringRun=input_stable,sourceSha256=before,inputSha256=inputs,
            binary=str(binary),binarySha256=sha(binary)if binary.exists()else None,fixture=str(fixture),fixtureSha256=sha(fixture)if fixture.exists()else None,results=steps,
            limits=['Host tests with original authored CC0 fixture; not a physical Android test.',
                    'Android uses its existing playback panel instead of map-authored replay button layouts.',
                    'Replay state is local and never exposed to synchronized trigger memory or recorded as gameplay input.'])
        a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return not report['passed']
from retained_sources102 import augment_sources102
_historical_sources102=sources
def sources():return augment_sources102(ROOT,_historical_sources102(),__file__)
if __name__=='__main__':raise SystemExit(main())
