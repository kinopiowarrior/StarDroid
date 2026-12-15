#!/usr/bin/env python3
"""Fresh-build the EUD reader against independent build95/schema8, build96/schema9 and build97/schema10 saves."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,shutil,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def sources(root):
    paths=[*list((root/'native').rglob('*.h')),*list((root/'native').rglob('*.cpp')),
           *list((root/'native-engine').rglob('*.h')),*list((root/'native-engine/web').glob('*.cpp'))]
    if root==ROOT:
        paths += [ROOT/'tests'/f for f in ('run_eud_save98.py','native_eud_save98.cpp','native_eud98_legacy.cpp','eud98_legacy_digest.h','native_eud_save97_base.cpp','native_eud97_legacy.cpp','eud97_legacy_digest.h','eud_layout97_checks.h','native_eud_layout97.cpp','native_eud_save96.cpp','native_eud_save95.cpp','native_eud96_legacy.cpp','create_eud_save95.py','create_ums_fixtures89.py')]
    return {str(p.relative_to(root)):sha(p)for p in sorted(paths)}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',required=True,type=Path)
    p.add_argument('--baseline95',type=Path,default=ROOT.parent/'StarDroid-1.1.1-UMS-test95')
    p.add_argument('--baseline96',type=Path,default=ROOT.parent/'StarDroid-1.1.1-UMS-test96')
    p.add_argument('--baseline97',type=Path,default=ROOT.parent/'StarDroid-1.1.1-UMS-test97')
    p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-save98')
    p.add_argument('--report',type=Path,default=ROOT/'validation/eud-save98.json')
    p.add_argument('--skip-build',action='store_true')
    p.add_argument('--baseline-cache',type=Path,help='Reuse only hash-verified immutable exporters; old saves are freshly exported again.')
    p.add_argument('--baseline-receipt',type=Path,help='Prior run receipt proving the cached exporters and their source/input identities.')
    a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
    baseline=a.baseline95.resolve();data=a.data.resolve();before=sources(ROOT);old_before=sources(baseline);baseline96=a.baseline96.resolve();old96_before=sources(baseline96);baseline97=a.baseline97.resolve();old97_before=sources(baseline97)
    files=[data/f for f in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]
    ordinary=ROOT/'app/src/main/assets/native/weave.scx';files.append(ordinary)
    inputs={str(f):sha(f)for f in files};commands=[];results=[];complete=False;reused=None
    def run(name,command,timeout=900):
        cmd=list(map(str,command));commands.append(cmd)
        exe=Path(cmd[0]);
        if exe.is_file()and not os.access(exe,os.X_OK):exe.chmod(exe.stat().st_mode|0o111)
        try:
            r=subprocess.run(cmd,cwd=ROOT,text=True,capture_output=True,timeout=timeout)
            code,output=r.returncode,r.stdout+r.stderr
        except subprocess.TimeoutExpired as e:
            decode=lambda v:v.decode('utf-8','replace')if isinstance(v,bytes)else(v or '')
            code,output=-1,decode(e.stdout)+decode(e.stderr)+f'\nFAIL timed out after {timeout} seconds\n'
        log=out/(name+'.log');log.write_text(output)
        good=code==0;results.append(dict(name=name,passed=good,exitCode=code,log=str(log),summary=[s for s in output.splitlines()if s.startswith(('PASS','FAIL'))]))
        print(('PASS 'if good else 'FAIL ')+name,flush=True)
        if not good:raise RuntimeError(output[-8000:])
    try:
        run('fixture',[sys.executable,ROOT/'tests/create_eud_save95.py',out/'eud-save95.scx'])
        if bool(a.baseline_cache)!=bool(a.baseline_receipt):raise RuntimeError('Provide both baseline cache and receipt')
        if a.baseline_cache:
            cached=json.loads(a.baseline_receipt.read_text());cache=a.baseline_cache.resolve()
            expected=[('baseline95SourceSha256',old_before,'untouched95BaselineUnchanged'),('baseline96SourceSha256',old96_before,'untouched96BaselineUnchanged'),('baseline97SourceSha256',old97_before,'untouched97BaselineUnchanged')]
            for key,value,stable in expected:
                if not cached.get(stable) or cached.get(key)!=value:raise RuntimeError('Cached immutable baseline source changed: '+key)
            if not cached.get('originalArchivesUnchanged') or cached.get('inputSha256')!=inputs:raise RuntimeError('Cached exporter game inputs changed')
            generations=('native_eud96_legacy.cpp','native_eud97_legacy.cpp','native_eud98_legacy.cpp','eud97_legacy_digest.h','eud98_legacy_digest.h')
            generator_hashes={}
            for name in generations:
                key='tests/'+name;digest=sha(ROOT/key)
                if cached.get('sourceSha256',{}).get(key)!=digest:raise RuntimeError('Cached exporter generator changed: '+key)
                generator_hashes[key]=digest
            exports=[name for name in ('baseline-export','baseline-eud-export','baseline96-export','baseline96-eud-export','baseline97-export','baseline97-eud-export')]
            old_steps={step['name']:step for step in cached.get('results',[])}
            if any(not old_steps.get(name,{}).get('passed') for name in exports):raise RuntimeError('Cached independent export did not pass')
            binary_hashes={}
            for name in ('legacy','legacy96','legacy97'):
                digest=sha(cache/name)
                if cached.get('artifactSha256',{}).get(name)!=digest:raise RuntimeError('Cached exporter binary changed: '+name)
                binary_hashes[name]=digest
                if cache/name!=out/name:shutil.copy2(cache/name,out/name)
            if cached.get('artifactSha256',{}).get('eud-save95.scx')!=sha(out/'eud-save95.scx'):raise RuntimeError('Cached synthetic fixture differs')
            reused={'receiptSha256':sha(a.baseline_receipt),'binarySha256':binary_hashes,'generatorSha256':generator_hashes,'allBaselineSourcesVerified':True,'allOriginalInputsVerified':True,'oldSavesFreshlyExported':True}
            print('PASS verified immutable exporter reuse',flush=True)
        if not a.skip_build:
            flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
            includes=lambda root:['-I'+str(root/'native-engine'/p)for p in ('','ui','web')]
            run('smacker-build',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
            if not reused:
                run('baseline-build',['g++',*flags,*includes(baseline),'-DSTARDROID_BASELINE_RUNTIME="'+str(baseline/'native/runtime.cpp')+'"',ROOT/'tests/native_eud96_legacy.cpp',baseline/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'legacy'])
                run('baseline96-build',['g++',*flags,*includes(baseline96),'-DSTARDROID_BASELINE_RUNTIME="'+str(baseline96/'native/runtime.cpp')+'"',ROOT/'tests/native_eud97_legacy.cpp',baseline96/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'legacy96'])
                run('baseline97-build',['g++',*flags,*includes(baseline97),'-DSTARDROID_BASELINE_RUNTIME="'+str(baseline97/'native/runtime.cpp')+'"',ROOT/'tests/native_eud98_legacy.cpp',baseline97/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'legacy97'])
            run('candidate-build',['g++',*flags,*includes(ROOT),ROOT/'tests/native_eud_save98.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'current'])
        run('baseline-export',[out/'legacy',data,ordinary,out/'source95.save'])
        run('baseline-eud-export',[out/'legacy',data,out/'eud-save95.scx',out/'eud95.save'])
        run('baseline96-export',[out/'legacy96',data,ordinary,out/'source96.save'])
        run('baseline96-eud-export',[out/'legacy96',data,out/'eud-save95.scx',out/'eud96.save'])
        run('baseline97-export',[out/'legacy97',data,ordinary,out/'source97.save'])
        run('baseline97-eud-export',[out/'legacy97',data,out/'eud-save95.scx',out/'eud97.save'])
        run('native',[out/'current',data,ordinary,out/'eud-save95.scx',out/'source95.save',out/'eud95.save',out/'source96.save',out/'eud96.save',out/'source97.save',out/'eud97.save'])
        complete=True
    finally:
        source_stable=before==sources(ROOT);baseline_stable=old_before==sources(baseline);baseline96_stable=old96_before==sources(baseline96);baseline97_stable=old97_before==sources(baseline97)
        input_stable=all(sha(Path(path))==digest for path,digest in inputs.items())
        report=dict(build=98,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=complete and source_stable and baseline_stable and baseline96_stable and baseline97_stable and input_stable,
                    complete=complete,sourcesUnchangedDuringRun=source_stable,untouched95BaselineUnchanged=baseline_stable,untouched96BaselineUnchanged=baseline96_stable,untouched97BaselineUnchanged=baseline97_stable,originalArchivesUnchanged=input_stable,
                    buildSkipped=a.skip_build,reusedImmutableExporters=reused,commands=commands,results=results,sourceSha256=before,baseline95SourceSha256=old_before,baseline96SourceSha256=old96_before,baseline97SourceSha256=old97_before,inputSha256=inputs,
                    artifactSha256={f:sha(out/f)for f in ('legacy97','source97.save','source97.save.continuation','source97.save.framezero','source97.save.techflags','eud97.save','eud97.save.continuation','eud97.save.framezero','eud97.save.techflags','legacy','legacy96','source96.save','source96.save.continuation','source96.save.framezero','source96.save.techflags','eud96.save','eud96.save.continuation','eud96.save.framezero','eud96.save.techflags','current','eud-save95.scx','source95.save','source95.save.continuation','eud95.save','eud95.save.continuation')if(out/f).exists()},
                    scope='Schema11 exact25-byte shared host identity and independent unchanged97 schema10 ordinary/EUD saves with full saved-state projection (local recorder-enabled switch normalized) and240-frame continuation. Independent unchanged-build96 schema9 ordinary ended-state stability and EUD240-frame canonical world continuation; schema10 mutable terrain, stock buttons, brightness/portrait/speed, initial roster/title, region AI/panic/resource guards and candidate-DAT layout rewind; independent unchanged-build95 schema8 ordinary ended-state stability and EUD240-frame continuation; schema 9 packed text/roster/legacy-location state, graphics/stat-text/AI overlays, raw technology bytes, sprite/image pointer stability, asset identity, hashing, rewind and atomic validation; retained packed 8 MiB VM, DAT/buttons/requirements/Flingy, key/camera, replay admission and 192-frame exact replay',
                    limitations=['Host simulation with caller-owned game data; no physical Android test.','Original generated fixture validates supported EUD operations; broader unchanged-map progression is reported separately.'])
        a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
