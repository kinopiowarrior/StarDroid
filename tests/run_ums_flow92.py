#!/usr/bin/env python3
"""Exercise production trigger flow and CHK cursors using caller-owned MPQs."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, shutil, subprocess, tempfile

root = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--data', type=Path, required=True)
p.add_argument('--engine-dir', type=Path, default=root/'native-engine')
p.add_argument('--skip-build', action='store_true')
p.add_argument('--report', type=Path, default=root/'validation/ums-flow92.json')
a = p.parse_args()
stage = a.engine_dir.resolve()
out = root/'build-native/ums-flow92'
out.mkdir(parents=True, exist_ok=True)
def digest(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1024*1024), b''): h.update(chunk)
    return h.hexdigest()
def hashes():
    paths = [Path(__file__).resolve(), root/'patches/native-ums-flow92.patch',
             *[root/'tests'/name for name in ('native_ums_flow92.cpp', 'native_ums_trigger_loader92.cpp', 'native_ums_triggers89.cpp', 'native_ums_mapdata89.cpp')],
             *sorted((root/'native').rglob('*.h')), *sorted((root/'native').rglob('*.cpp')),
             *sorted(stage.glob('*.h')), *sorted((stage/'ui').glob('*.h')), *sorted((stage/'web').glob('*.h'))]
    return {os.path.relpath(f, root): digest(f) for f in paths}
files = {f.name.casefold(): f.resolve() for f in a.data.iterdir() if f.is_file()}
names = ['StarDat.mpq','BrooDat.mpq','Patch_rt.mpq','STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq']
for name in names:
    if name.casefold() not in files: p.error('Missing caller archive: '+name)
archive_hashes = {name: digest(files[name.casefold()]) for name in names[:3]}
base = root/'app/src/main/assets/native/weave.scx'
base_hash = digest(base)
before = hashes()
smacker = out/'smacker.o'
flow = out/'native-ums-flow92'
loader = out/'native-ums-trigger-loader92'
commands = [
    ['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],
    [os.environ.get('CXX','g++'),'-std=c++17','-O0','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER', *['-I'+str(d) for d in [stage,stage/'ui',stage/'web']], str(root/'tests/native_ums_flow92.cpp'),str(root/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(flow)],
    [os.environ.get('CXX','g++'),'-std=c++17','-O1','-pthread','-I'+str(stage),str(root/'tests/native_ums_trigger_loader92.cpp'),'-o',str(loader)],
]
if not a.skip_build:
    for command in commands: subprocess.run(command, cwd=root, check=True)
results = []
with tempfile.TemporaryDirectory(prefix='data-',dir=out) as tmp:
    for name in names:
        target = Path(tmp)/name
        try: target.symlink_to(files[name.casefold()])
        except OSError: shutil.copy2(files[name.casefold()], target)
    for binary, argv in [(flow,[tmp]),(loader,[tmp,str(base)])]:
        r = subprocess.run([str(binary),*argv],cwd=root,capture_output=True,text=True,timeout=240)
        print(r.stdout+r.stderr,end='',flush=True)
        results.append({'name':binary.name,'exitCode':r.returncode,'stdout':r.stdout,'stderr':r.stderr,'binarySha256':digest(binary)})
after = hashes()
unchanged = before == after
inputs_unchanged = archive_hashes == {name:digest(files[name.casefold()]) for name in names[:3]} and base_hash == digest(base)
passed = unchanged and inputs_unchanged and all(r['exitCode']==0 for r in results)
report = {'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':passed,
          'sourceUnchangedDuringRun':unchanged,'callerInputsUnchangedDuringRun':inputs_unchanged,
          'scope':'Real native pause ownership/automatic resume, applicability, shared Wait and preservation, save continuation and replay clocks; encoded cinematic flags/actions58/59; raw CHK cursor0/1/63/64/255, disabled actions/triggers and invalid runtime bounds. No original-engine differential, Android device or new Escape input routing.',
          'buildSkipped':a.skip_build,'buildCommands':commands,'sourcesBefore':before,'sourcesAfter':after,
          'callerArchiveSha256':archive_hashes,'baseMapSha256':base_hash,'results':results}
a.report.parent.mkdir(parents=True,exist_ok=True)
a.report.write_text(json.dumps(report,indent=2)+'\n')
if not passed: raise SystemExit(1)
