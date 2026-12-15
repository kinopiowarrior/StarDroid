#!/usr/bin/env python3
"""Source-bound strict diagnosis; validation success is NOT Poker playability."""
import argparse
import datetime
import hashlib
import json
from pathlib import Path
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
MAP_SHA = '9a527bf55b90ee0abcc0fd6644ee7243304fc2bbb93a5fbe6c590deb9df74d7f'
CASES = [('legacy-gate', 2, 2, 'legacy'), ('classic-wireframes', 2, 0, 'wireframe'),
         ('modern-expanded', 2, 2, 'control'), ('classic-expanded', 1, 2, 'control')]

def sha(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024*1024), b''): h.update(block)
    return h.hexdigest()

def sources():
    files = {p for d in ('native-engine', 'native', 'vendor') for p in (ROOT/d).rglob('*') if p.is_file()}
    files.update(ROOT/p for p in ('tests/native_poker168.cpp', 'tests/run_poker168.py',
        'tests/native_ums_integration89.cpp', 'tests/native_mission_extract.cpp',
        'patches/native-eud168.patch', 'scripts/prepare_native.py'))
    return {str(p.relative_to(ROOT)): sha(p) for p in sorted(files)}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--map', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT/'build-native/poker168/final')
    parser.add_argument('--skip-build', action='store_true')
    args = parser.parse_args()
    if sha(args.map) != MAP_SHA: parser.error('The original Poker Defense7.1.4 map hash differs')
    out=args.output.resolve();out.mkdir(parents=True,exist_ok=True)
    before=sources();inputs={str(p.resolve()):sha(p) for p in (args.map, *(args.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')))}
    binary=out/'native-poker168';receipt=out/'binary-sources.json';steps=[];runs=[];errors=[]
    def run(name,command,timeout=1800):
        log=out/(name+'.log');start=time.monotonic()
        with log.open('w') as stream:
            p=subprocess.run(list(map(str,command)),cwd=ROOT,stdout=stream,stderr=subprocess.STDOUT,timeout=timeout)
        row={'name':name,'command':list(map(str,command)),'exitCode':p.returncode,'seconds':round(time.monotonic()-start,2),'log':str(log),'logSha256':sha(log)}
        print(name,p.returncode,flush=True)
        return row
    try:
        if args.skip_build:
            old=json.loads(receipt.read_text())
            # The Python report driver is not a compiler input. Its current hash
            # is recorded separately in the run's complete source inventory.
            linked = lambda inventory: {k: v for k, v in inventory.items() if k != 'tests/run_poker168.py'}
            if linked(old['sources']) != linked(before) or old['binarySha256'] != sha(binary):
                raise RuntimeError('Stale binary/compiler-input receipt')
        else:
            steps.append(run('compile-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']))
            compiler=ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++'
            steps.append(run('compile-native',[compiler,'--target=x86_64-linux-gnu','-std=c++17','-O0','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
                *('-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')),ROOT/'tests/native_poker168.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',binary]))
            if any(s['exitCode'] for s in steps):raise RuntimeError('Compilation failed')
            if sources()!=before:raise RuntimeError('Sources changed during compilation')
            receipt.write_text(json.dumps({'sources':before,'binarySha256':sha(binary)},indent=2)+'\n')
        for name,timing,profile,expected in CASES:
            row=run(name,[binary,args.data.resolve(),args.map.resolve(),timing,profile,expected])
            parsed=[json.loads(line[7:]) for line in Path(row['log']).read_text().splitlines() if line.startswith('RESULT ')]
            row['summary']=parsed[-1] if len(parsed)==1 else {};row['resultCount']=len(parsed)
            if row['exitCode'] or row['summary'].get('validationPassed') is not True:errors.append(name+' did not match its strict expected blocker')
            runs.append(row)
    except (OSError,ValueError,KeyError,RuntimeError,subprocess.TimeoutExpired) as error:errors.append(str(error))
    after=sources();inputs_after={p:sha(p) for p in inputs};stable=before==after and inputs==inputs_after
    if not stable:errors.append('Input or source changed during validation')
    passed=not errors and len(runs)==len(CASES)
    report={'build':168,'validationPassed':passed,'mapPlayable':False,'fullPlaythrough':False,
        'status':'strict-blocker-confirmed' if passed else 'validation-incomplete','createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'sourceSha256':before,'inputSha256':inputs,'originalMap':{'path':str(args.map.resolve()),'sha256':MAP_SHA,'bytes':args.map.stat().st_size,'modified':False},
        'sourcesAndInputsUnchanged':stable,'binarySha256':sha(binary) if binary.exists() else None,'binarySourceReceiptSha256':sha(receipt) if receipt.exists() else None,
        'steps':steps,'runs':runs,'errors':errors,'physicalDeviceTested':False,
        'requiredMapSetting':'Custom Game > Use Map Settings > EUD options > 64-bit wireframes; Continue after EUD errors OFF',
        'settingAutomaticallySelected':False,'requiresNewMatch':True,
        'ordinaryCardInputTested':False,'roundProgressVerified':False,'mapSaveReplayContinuationVerified':False,
        'limitations':['The unmodified map still stops strictly after Poker Start and the first five cards. It is not playable.',
            'The next persistent write changes a live Zealot CUnit+0x94 button-set ID from77 to37, preserving cloak/movement bytes. Independent per-unit button-set replacement remains unsupported.',
            'Classic wireframe compatibility is not usable for this map; its existing 64-bit wireframe option is required, independent of SD/HD graphics mode.',
            'Card exchange, ordinary gameplay input, waves, payout, full game, and actual-map save/replay continuation remain blocked and unverified.',
            'The legacy-gate case tests the old capability path in the new engine. Genuine previous-build replay/save parity is separately checked by eud-legacy168.json.',
            'No ignored errors, altered map bytes, synthetic input memory, or invented missing data are used.']}
    path=ROOT/'validation/poker168.json';path.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'validationPassed':passed,'mapPlayable':False,'report':str(path),'errors':errors}))
    return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
