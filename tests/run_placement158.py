#!/usr/bin/env python3
"""Production native placement-mask/raster checks using synthetic engine state."""
from pathlib import Path
import hashlib,json,os,shlex,subprocess,time
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'build-native/placement158';OUT.mkdir(parents=True,exist_ok=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d)for d in ('','ui','web')]]
cxx=os.environ.get('CXX','g++');units=[ROOT/'tests/native_placement158.cpp',ROOT/'native/generated/wasm_backend.cpp']
deps={Path(__file__).resolve(),ROOT/'vendor/libsmacker/smacker.c',ROOT/'patches/native-placement158.patch',ROOT/'scripts/prepare_native.py'}
raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',*map(str,units)],text=True,cwd=ROOT)
for line in raw.replace('\\\n',' ').splitlines():
 for name in shlex.split(line.partition(':')[2]):deps.add((ROOT/name).resolve())
before={str(f.relative_to(ROOT)):sha(f)for f in deps if f.is_relative_to(ROOT)}
subprocess.run(['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',OUT/'smacker.o'],check=True)
start=time.monotonic();build=subprocess.run([cxx,*flags,*units,OUT/'smacker.o','-o',OUT/'placement158'],capture_output=True,text=True)
(OUT/'compile.log').write_text(build.stdout+build.stderr)
if build.returncode:raise RuntimeError(build.stderr[-8000:])
run=subprocess.run([OUT/'placement158',OUT/'partial-red.ppm'],text=True,capture_output=True);(OUT/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode()
assert before=={name:sha(ROOT/name)for name in before},'Production/test source changed during run'
result=json.loads(next(s[7:]for s in run.stdout.splitlines()if s.startswith('RESULT ')))
report={'passed':True,'result':result,'cases':[s for s in run.stdout.splitlines()if s.startswith('PASS ')],'sourceSha256':before,'seconds':time.monotonic()-start,'executableSha256':sha(OUT/'placement158'),'rasterSha256':sha(OUT/'partial-red.ppm'),'scope':'Actual compiled native runtime, campaign_ui placement collector and unchanged can_place_building validator. Synthetic unit/map state exercises per-cell errors, collisions and fixed-cursor spatial-index movement. Direct production fills check half-strength authored red/green PCX remaps at every pixel, no border/gap/hatch, full 32px cells, clipping, padding and ordered indexed/GPU SceneSink retirement. Real draw_callback/ghost routing checks geyser and detached add-on guide outlines, normal filled footprints and cursor ordering with synthetic transparent building art. Actual pointer/placement/command paths cover all three refinery types and six detached-addon types with the exact157 method as a negative control; palette/remap cache invalidation is checked. Snapshot assertions cover the state object plus dynamic tiles, units/sprites, spatial indices and outgoing commands.','limits':['No original MPQ match, physical Android rendering or real GLES context.','Moving blockers update actual production spatial index using synthetic positions; this is not a full pathfinding playthrough.','HD/GPU coverage test uses the production DetailPlane plus a recording SceneSink, not phone GPU measurements.']}
(ROOT/'validation/placement158.json').write_text(json.dumps(report,indent=2)+'\n')
