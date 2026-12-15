#!/usr/bin/env python3
"""Exercise production CASC cinematic selection with synthetic locale assets."""
from pathlib import Path
import hashlib,json,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
files=[ROOT/'native/remastered/casc_import.cpp',ROOT/'native/remastered/casc_import.h',ROOT/'tests/casc_movies144.cpp',Path(__file__)]
before={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest()for f in files}
with tempfile.TemporaryDirectory(prefix='casc-movies144-') as temporary:
 out=Path(temporary);tool=out/'check'
 subprocess.run(['g++','-std=c++17','-O2','-I'+str(ROOT/'third_party/casclib/src'),str(files[0]),str(files[2]),'-o',str(tool)],check=True)
 r=subprocess.run([str(tool),str(out/'cases')],capture_output=True,text=True,check=True)
 result=json.loads(r.stdout)
assert before=={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest()for f in files},'Source changed during test'
report={'passed':True,'build':144,'result':result,'sourceSha256':before,'limitations':['Synthetic CASC API adapter tests selection, not codec decoding or Android playback. Real installation extraction is covered separately.']}
(ROOT/'validation/casc-movies144.json').write_text(json.dumps(report,indent=2)+'\n');print(r.stdout,end='')
