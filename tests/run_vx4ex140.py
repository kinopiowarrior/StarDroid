#!/usr/bin/env python3
"""Bind actual CASC/legacy terrain pixels, native runtime, EUD and saves to build140."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, re, shlex, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda:f.read(4*1024*1024),b''):h.update(block)
    return h.hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ['legacy','classic','modern','work']:p.add_argument('--'+name,type=Path,required=True)
    p.add_argument('--report',type=Path,default=ROOT/'validation/vx4ex140.json')
    p.add_argument('--reuse-verified-binaries',action='store_true',help='Reuse only previous report binaries with identical compiler inputs and matching binary hashes')
    a=p.parse_args();work=a.work.resolve();assert not work.is_relative_to(ROOT);work.mkdir(parents=True,exist_ok=True)
    engine=int(re.search(r'constexpr uint32_t ENGINE=(\d+);',(ROOT/'native/replay.h').read_text()).group(1));assert engine==140
    cxx=os.environ.get('CXX','g++')
    flags=['-std=c++17','-O0','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
    flags+=['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')]
    tests={'asset':'native_vx4ex140.cpp','runtime':'native_vx4ex_runtime140.cpp','retained-eud':'native_eud_terrain99.cpp'}
    paths={Path(__file__).resolve(),ROOT/'tests/create_vx4ex140.py',ROOT/'tests/create_eud_terrain99.py',ROOT/'tests/create_terrain110.py',ROOT/'tests/create_eud_vm95.py',ROOT/'tests/create_ums_fixtures89.py',ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'scripts/prepare_native.py',ROOT/'patches/native-vx4ex140.patch',ROOT/'vendor/libsmacker/smacker.c'}
    units=[ROOT/'tests'/s for s in tests.values()]+[ROOT/'native/generated/wasm_backend.cpp']
    raw=subprocess.check_output([cxx,*flags,'-MM','-MT','dep',*units],cwd=ROOT,text=True)
    compiler_paths={'vendor/libsmacker/smacker.c'}
    for line in raw.replace('\\\n',' ').splitlines():
        for path in shlex.split(line.partition(':')[2]):
            resolved=(ROOT/path).resolve();paths.add(resolved);compiler_paths.add(str(resolved.relative_to(ROOT)))
    binding=lambda:{str(path.relative_to(ROOT)):sha(path) for path in sorted(paths)}
    assets=[*sorted(a.classic.rglob('*')),*[a.legacy/n for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']],*[a.modern/n for n in ['STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq']]]
    assets=[x.resolve() for x in assets if x.is_file()]
    inputs=lambda:{str(path):sha(path) for path in assets}
    before=binding();original=inputs();steps=[]
    prior=json.loads(a.report.read_text()) if a.reuse_verified_binaries and a.report.exists() else {}
    reusable=bool(prior) and all(prior.get('sourceSha256',{}).get(path)==before[path] for path in compiler_paths)
    def run(name,args,timeout=900):
        start=time.monotonic();cmd=list(map(str,args))
        result=subprocess.run(cmd,cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=timeout)
        log=work/(name+'.log');log.write_text(result.stdout)
        row={'name':name,'command':cmd,'exitCode':result.returncode,'seconds':round(time.monotonic()-start,3),'logSha256':sha(log)}
        for line in result.stdout.splitlines():
            if line.startswith('RESULT '):row['result']=json.loads(line[7:])
        steps.append(row);print(name,result.returncode,flush=True)
        if result.returncode:print(result.stdout[-6000:],flush=True)
        return result.returncode==0
    # Only case aliases, never copy/change imported archive content.
    def alias(name,source,mapping):
        target=work/name;target.mkdir(exist_ok=True)
        for dest,src in mapping.items():
            link=target/dest
            if link.is_symlink():link.unlink()
            assert not link.exists()
            link.symlink_to((source/src).resolve())
        return target
    legacy=alias('legacy-core',a.legacy,{'StarDat.mpq':'StarDat.mpq','BrooDat.mpq':'BrooDat.mpq','Patch_rt.mpq':'patch_rt.mpq','patch_rt.mpq':'patch_rt.mpq'})
    modern=alias('modern-core',a.modern,{'StarDat.mpq':'STARDAT.MPQ','BrooDat.mpq':'BROODAT.MPQ','Patch_rt.mpq':'patch_rt.mpq','patch_rt.mpq':'patch_rt.mpq'})
    fixture=work/'fixtures'
    okay=run('fixtures',['python3',ROOT/'tests/create_vx4ex140.py','--output-dir',fixture])
    okay=okay and run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',work/'smacker.o'])
    for label,name in tests.items():
        extra=[] if label=='asset' else [ROOT/'native/generated/wasm_backend.cpp',work/'smacker.o']
        command=[cxx,*flags,ROOT/'tests'/name,*extra,'-o',work/label]
        previous_compile=next((row for row in prior.get('steps',[]) if row['name']=='compile-'+label),{})
        if okay and reusable and previous_compile.get('command')==list(map(str,command)) and (work/label).exists() and prior.get('binarySha256',{}).get(label)==sha(work/label):
            steps.append({'name':'compile-'+label,'command':list(map(str,command)),'exitCode':0,'reusedVerifiedBinary':True,'compilerInputsUnchanged':True})
            print('reuse-'+label,flush=True)
        else:
            okay=okay and run('compile-'+label,command)
        args=[legacy,a.classic.resolve(),fixture] if label=='asset' else ([modern,fixture] if label=='runtime' else [legacy,fixture])
        okay=okay and run(label,[work/label,*args])
    stable=before==binding();unmodified=original==inputs()
    report={'passed':okay and stable and unmodified,'testedBuild':140,'sourceDeclaredEngineVersion':engine,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'sourceSha256':before,'sourcesUnchangedDuringRun':stable,'inputSha256':original,'inputsUnchangedDuringRun':unmodified,'steps':steps,'binarySha256':{k:sha(work/k) for k in tests if (work/k).exists()},'fixtureSha256':{str(p.relative_to(fixture)):sha(p) for p in sorted(fixture.glob('*.scx'))},'limits':['Host native CPU renderer; no physical Android claim.','CASC-derived VX4EX references cannot be represented by classic packed16-bit VX4 EUD memory. Direct access gives a specific failure; CV5, VF4, VR4 and cached map terrain retain their fixed ABI.','Original legacy VX4 EUD reads/writes, rendering, saves and 720-frame replay retain the original regression assertions.','Caller-owned raw game assets and generated private MPQs are not part of the source deliverable.']}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
