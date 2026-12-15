#!/usr/bin/env python3
"""Validate native presentation-locale routes using caller-owned game data.

Locale folders deliberately contain distinct original English recordings: they
test routing/fallback, not availability of translated retail language packs.
"""
from pathlib import Path
import argparse, hashlib, json, shutil, struct, subprocess, time
from create_ums_fixtures89 import scenario, chunk, unit
from create_content_import128 import mpq

ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def core(folder):
    if (folder/'mpq').is_dir():folder=folder/'mpq'
    files={p.name.lower():p.resolve() for p in folder.iterdir() if p.is_file()}
    return [files[n] for n in ('stardat.mpq','broodat.mpq','patch_rt.mpq')]
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--classic-core',type=Path,required=True)
    p.add_argument('--imported-core',type=Path,required=True)
    p.add_argument('--generation',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--skip-build',action='store_true')
    args=p.parse_args();out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    assert not out.is_relative_to(ROOT)
    raw=scenario('settings');sections={};pos=0
    while pos<len(raw):
        name=raw[pos:pos+4];n=struct.unpack_from('<I',raw,pos+4)[0];pos+=8;sections[name]=raw[pos:pos+n];pos+=n
    sections[b'OWNR']=bytes([6,5,0,0,0,0,0,0,0,0,0,7]);sections[b'UNIT']=unit(0,0,700,700,1);sections[b'TRIG']=b''
    wav=args.generation/'classic/sound/zerg/ultra/zulwht00.wav'
    original=args.generation/'classic/sound/terran/marine/tmawht01.wav'
    assert wav.is_file() and original.is_file()
    mapfile=out/'locale149.scx'
    mapfile.write_bytes(mpq({'staredit/scenario.chk':b''.join(chunk(k.decode(),v) for k,v in sections.items()),'sound/misc/locale149.wav':original.read_bytes()}))
    ogg=out/'voice149.ogg'
    subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-i',str(wav),'-c:a','libvorbis',str(ogg)],check=True)
    binary=out/'native-locales149'
    start=time.monotonic()
    engine=ROOT/'native-engine'
    flags=['-std=c++17','-O0','-g0','-ffunction-sections','-fdata-sections','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
    includes=['-I'+str(d) for d in (engine,engine/'ui',engine/'web')]
    paths=[]
    for unitfile in ('tests/native_locales149.cpp','native/generated/wasm_backend.cpp'):
        dependencies=subprocess.check_output(['g++',*flags,*includes,'-MM',str(ROOT/unitfile)],text=True)
        paths += [Path(s).resolve() for s in dependencies.replace('\\\n',' ').split(':',1)[1].split()]
    paths += [ROOT/'vendor/libsmacker/smacker.c',ROOT/'vendor/libsmacker/smacker.h',ROOT/'scripts/prepare_native.py',ROOT/'patches/native-content-languages149.patch',ROOT/'tests/run_locales_native149.py',ROOT/'tests/create_ums_fixtures89.py',ROOT/'tests/create_content_import128.py',ROOT/'scripts/rebuild_mission_mpq.py']
    inputs={str(x.relative_to(ROOT)):sha(x) for x in sorted(set(paths)) if x.is_relative_to(ROOT)}
    if not args.skip_build:
        subprocess.run(['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')],check=True)
        cmd=['g++',*flags,*includes,'-c',str(ROOT/'tests/native_locales149.cpp'),'-o',str(out/'test.o')]
        result=subprocess.run(cmd,capture_output=True,text=True);(out/'compile.log').write_text(result.stdout+result.stderr)
        if result.returncode:raise RuntimeError((result.stdout+result.stderr)[-10000:])
        subprocess.run(['g++',*flags,*includes,'-c',str(ROOT/'native/generated/wasm_backend.cpp'),'-o',str(out/'backend.o')],check=True)
        subprocess.run(['g++','-pthread','-Wl,--gc-sections',str(out/'test.o'),str(out/'backend.o'),str(out/'smacker.o'),'-o',str(binary)],check=True)
        assert all(sha(ROOT/name)==value for name,value in inputs.items()),'Native source changed during compilation'
        (out/'compiled-inputs.json').write_text(json.dumps(inputs,indent=2))
    else:assert inputs==json.loads((out/'compiled-inputs.json').read_text()),'Native test executable is stale'
    assert all(sha(ROOT/name)==value for name,value in inputs.items()),'Native test executable is stale'
    results=[];archives={}
    for name,folder in [('original-classic',args.classic_core),('remastered-derived-classic',args.imported_core)]:
        if (out/name).exists():shutil.rmtree(out/name)
        files=core(folder);archives[name]={x.name:sha(x) for x in files}
        command=[str(binary),*[str(x) for x in files],str(mapfile),str(out/name),str(wav),str(ogg)]
        run=subprocess.run(command,capture_output=True,text=True,timeout=180)
        text=run.stdout+run.stderr;(out/(name+'.log')).write_text(text);print(name,text,flush=True)
        parsed=[json.loads(line[7:]) for line in run.stdout.splitlines() if line.startswith('RESULT ')]
        results.append({'dataset':name,'passed':run.returncode==0 and len(parsed)==1 and parsed[0]['passed'],'result':parsed[0] if parsed else {},'logSha256':hashlib.sha256(text.encode()).hexdigest()})
    stable=all(sha(ROOT/name)==value for name,value in inputs.items())
    report={'passed':stable and all(x['passed'] for x in results),'testedBuild':149,'sourceSha256':inputs,'sourceUnchangedDuringRun':stable,'binarySha256':sha(binary),'archiveSha256':archives,'audioInputs':{str(x.relative_to(args.generation)):sha(x) for x in (wav,original)},'results':results,'physicalAndroid':False,'scope':'Production native resource loader, explicit archive reads, embedded map precedence, EUD custom archive order, native unit sound cache invalidation, Ogg and WAV PCM mixer, configured locale fallback and disabled mode. Synthetic locale folders distinguish paths using caller-owned English recordings; translated retail audio for all locales is not claimed. Core/EUD table bytes and simulation checksum remain unchanged.','runSeconds':round(time.monotonic()-start,3)}
    (ROOT/'validation/locales-native149.json').write_text(json.dumps(report,indent=2)+'\n')
    if not report['passed']:raise SystemExit(1)
    print('PASS validation/locales-native149.json')
if __name__=='__main__':main()
