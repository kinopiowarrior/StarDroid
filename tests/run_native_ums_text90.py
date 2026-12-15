#!/usr/bin/env python3
"""Build and run native UMS names/card regression using caller-owned game MPQs."""
from pathlib import Path
import argparse,hashlib,json,os,subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('maps',type=Path,nargs='+');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
out=root/'build-native/host';out.mkdir(parents=True,exist_ok=True)
binary=out/'native-ums_text90';smacker=out/'smacker-text90.o';stage=root/'native-engine';stamp=out/'ums_text90-inputs.json'
inputs=[Path(__file__),root/'tests/native_ums_text90.cpp']+sorted((root/'native').rglob('*.h'))+sorted((root/'native').rglob('*.cpp'))+sorted(stage.rglob('*.h'))+sorted(stage.rglob('*.cpp'))+[root/'vendor/libsmacker/smacker.c']
def hashes():return {str(f.relative_to(root)):hashlib.sha256(f.read_bytes()).hexdigest() for f in inputs}
before=hashes()
if not a.skip_build:
 subprocess.run(['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],check=True)
 subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O0','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(x) for x in [stage,stage/'ui',stage/'web']],str(root/'tests/native_ums_text90.cpp'),str(root/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(binary)],check=True)
 if before!=hashes():raise RuntimeError('Native inputs changed during build; rerun after preparation completes.')
 stamp.write_text(json.dumps({'sourceSha256':before,'binarySha256':hashlib.sha256(binary.read_bytes()).hexdigest()},indent=2)+'\n')
else:
 built=json.loads(stamp.read_text())
 if built['sourceSha256']!=before or built['binarySha256']!=hashlib.sha256(binary.read_bytes()).hexdigest():raise RuntimeError('Existing test binary does not match current sources; rebuild without --skip-build.')
run=subprocess.run([str(binary),str(a.data),*map(str,a.maps)],capture_output=True,text=True,timeout=120)
print(run.stdout+run.stderr,end='');run.check_returncode()
if before!=hashes():raise RuntimeError('Native inputs changed during execution; rerun after preparation completes.')
report={'passed':True,'scope':'Native loaded map custom names, effective string-index queries, selected-unit card field framing and default fallback; no physical Android device','output':run.stdout.strip(),'maps':[{'filename':f.name,'sha256':hashlib.sha256(f.read_bytes()).hexdigest()} for f in a.maps],'sourceSha256':before,'binarySha256':hashlib.sha256(binary.read_bytes()).hexdigest()}
(root/'validation/ums-native-text90.json').write_text(json.dumps(report,indent=2)+'\n')
