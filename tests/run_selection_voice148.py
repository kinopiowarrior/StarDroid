#!/usr/bin/env python3
"""Exercise selection voices with caller-owned original and imported MPQs.

The old executable must come from the exact released source tree. Generated
fixtures contain no game assets. Output binaries/logs stay outside the source.
"""
from pathlib import Path
import argparse, hashlib, json, struct, subprocess, time, zipfile
from concurrent.futures import ThreadPoolExecutor
from create_ums_fixtures89 import scenario, mpq, chunk, unit

ROOT = Path(__file__).resolve().parents[1]

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def native_files(root):
    return sorted(p for d in ('native', 'native-engine') for p in (root/d).rglob('*')
                  if p.is_file() and p.suffix in {'.h', '.hpp', '.inc', '.cpp', '.c'})

def archives(path):
    files = {p.name.lower(): p.resolve() for p in path.iterdir() if p.is_file()}
    return [files[name] for name in ('stardat.mpq', 'broodat.mpq', 'patch_rt.mpq')]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--classic-core', type=Path, required=True)
    parser.add_argument('--imported-core', type=Path, required=True)
    parser.add_argument('--baseline-root', type=Path, required=True)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--skip-build', action='store_true')
    args = parser.parse_args()
    out = args.output.resolve(); old = args.baseline_root.resolve()
    assert not out.is_relative_to(ROOT), 'Keep private output outside the distributed source tree'
    out.mkdir(parents=True, exist_ok=True)
    # Bind the old runtime and every source-preparation input to the supplied
    # released archive. Prepared headers are generated, not in that ZIP.
    released_inputs = []
    with zipfile.ZipFile(args.baseline_source) as archive:
        for name in archive.namelist():
            parts = Path(name).parts
            if len(parts)<2 or name.endswith('/'): continue
            relative = Path(*parts[1:]); text = relative.as_posix()
            if not (text.startswith(('native/','patches/','vendor/')) or text in
                    ('UPSTREAM.json','CAMPAIGN-BUILD.json','scripts/prepare_native.py','scripts/prepare_presentation.py','scripts/prepare_feedback.py')): continue
            candidate = old/relative
            expected = hashlib.sha256(archive.read(name)).hexdigest()
            assert candidate.is_file() and sha(candidate)==expected, 'Released baseline input differs: '+text
            released_inputs.append({'path':text,'sha256':expected})
    source = scenario('settings'); sections = {}; at = 0
    while at < len(source):
        name = source[at:at+4]; n = struct.unpack_from('<I', source, at+4)[0]
        at += 8; sections[name] = source[at:at+n]; at += n
    placements = [(39,0,700,700),(39,0,900,700),(0,0,700,900),(131,0,1050,900)]
    sections[b'OWNR'] = bytes([6,5,0,0,0,0,0,0,0,0,0,7])
    sections[b'UNIT'] = b''.join(unit(*u,i+1) for i,u in enumerate(placements))
    sections[b'TRIG'] = b''
    mapfile = out/'selection-voice148.scx'
    mapfile.write_bytes(mpq(b''.join(chunk(k.decode('ascii'),v) for k,v in sections.items())))
    tracked = [Path(__file__), ROOT/'tests/native_selection_voice148.cpp',
               ROOT/'tests/create_ums_fixtures89.py', ROOT/'scripts/rebuild_mission_mpq.py',
               ROOT/'scripts/prepare_native.py', ROOT/'patches/native-selection-voice148.patch']
    tracked += native_files(ROOT)
    before = {str(p.relative_to(ROOT)):sha(p) for p in tracked}
    old_inputs = {str(p.relative_to(old)):sha(p) for p in native_files(old)}
    compiled = {'current':before, 'baseline':old_inputs}
    if not args.skip_build:
        subprocess.run(['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')],check=True)
        def compile_one(entry):
            label, tree = entry
            engine = tree/'native-engine'
            cmd = ['g++','-std=c++17','-O0','-g0','-ffunction-sections','-fdata-sections',
                   '-Wl,--gc-sections','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
            cmd += ['-I'+str(d) for d in (engine,engine/'ui',engine/'web')]
            cmd += ['-DSTARDROID_RUNTIME148="'+str(tree/'native/runtime.cpp')+'"',
                    str(ROOT/'tests/native_selection_voice148.cpp'),
                    str(tree/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(out/label)]
            result = subprocess.run(cmd,capture_output=True,text=True)
            (out/(label+'-compile.log')).write_text(result.stdout+result.stderr)
            if result.returncode: raise RuntimeError((result.stdout+result.stderr)[-12000:])
        with ThreadPoolExecutor(max_workers=2) as pool:
            list(pool.map(compile_one, [('baseline',old),('fixed',ROOT)]))
        (out/'compiled-inputs.json').write_text(json.dumps(compiled,sort_keys=True))
    else:
        assert json.loads((out/'compiled-inputs.json').read_text()) == compiled, 'Stale native executable'
    start = time.monotonic(); results = []; data = {}
    for dataset, folder in [('original-classic',args.classic_core),('fresh-remastered-import',args.imported_core)]:
        core = archives(folder); data[dataset] = {p.name:sha(p) for p in core}
        for label in ('baseline','fixed'):
            result = subprocess.run([str(out/label),*[str(p) for p in core],str(mapfile),label],
                                    cwd=ROOT,capture_output=True,text=True,timeout=180)
            output = result.stdout+result.stderr
            print(dataset,label,output,sep='\n',flush=True)
            (out/(dataset+'-'+label+'.log')).write_text(output)
            records = [json.loads(line[7:]) for line in result.stdout.splitlines() if line.startswith('RESULT ')]
            results.append({'dataset':dataset,'mode':label,'passed':result.returncode == 0 and len(records) == 1 and records[0]['passed'],
                            'result':records[0] if records else {},'outputSha256':hashlib.sha256(output.encode()).hexdigest()})
    stable = before == {str(p.relative_to(ROOT)):sha(p) for p in tracked}
    old_stable = old_inputs == {str(p.relative_to(old)):sha(p) for p in native_files(old)}
    report = {'passed':stable and old_stable and all(r['passed'] for r in results),'build':148,
              'sourceSha256':before,'baselineReleasedSourceSha256':sha(args.baseline_source),
              'baselineNativeFiles':[{'path':p,'sha256':s} for p,s in old_inputs.items()],
              'baselineInputsVerifiedAgainstReleasedArchive':released_inputs,
              'baselineCase':'Three previously audible normal selections; same unit remains selected during a 60-second quiet gap; first new click is normal and second is annoyed. Fresh selection already has four normal voices in the released version.',
              'behavior':'The current engine keeps four ordinary responses and then the ordered annoyed sequence across a quiet gap, retaining authored sound ranges and the selection debounce.',
              'timerNote':'Retail keeps the same-unit sequence while waiting. The test controls the steady-clock timestamp to exercise elapsed gaps without sleeping.',
              'scope':'Actual Android tap, desktop mouse and gamepad native input routes, production selection handler, real DAT/WAV loading and decoder/mixer. EUD-authored sound ranges, muted/suppressed clicks, groups/buildings/unit switches and unchanged simulation checksum.',
              'results':results,'archiveSha256':data,'binarySha256':{n:sha(out/n) for n in ('baseline','fixed')},
              'fixture':{'sha256':sha(mapfile),'license':'CC0-1.0','containsOwnedGameAssets':False},
              'sourcesUnchangedDuringRun':stable and old_stable,'physicalAndroid':False,'runSeconds':round(time.monotonic()-start,3)}
    report_path = ROOT/'validation/selection-voice148.json'
    report_path.write_text(json.dumps(report,indent=2)+'\n')
    if not report['passed']: raise SystemExit(1)
    print('PASS validation/selection-voice148.json')

if __name__ == '__main__': main()
