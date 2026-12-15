#!/usr/bin/env python3
"""Reproduce selection11 and test the production selection normalization.

Uses synthetic native units, real unit-ID/container/visibility predicates, and
exact production on_selection prefix before card/audio. Reverses only patch145
and verifies that baseline header against the retained1.8.2 build receipt.
No game data or Android device required.
"""
from pathlib import Path
import hashlib,json,re,subprocess,tempfile,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def body(source,signature):
 start=source.index(signature);at=source.index('{',start)+1;depth=1
 while depth:
  if source[at]=='{':depth+=1
  elif source[at]=='}':depth-=1
  at+=1
 return source[start:at]
def normalize(source,name):
 method=body(source,'\tvoid on_selection(bool) override {')
 end=method.index('\t\tmenu = 0;')
 return method[:end].replace('void on_selection(bool) override','void '+name+'()')+'\t}\n'
def main():
 out=ROOT/'build-native/selection145';out.mkdir(parents=True,exist_ok=True)
 engine=ROOT/'native-engine';header=engine/'web/sandbox.h';patch=ROOT/'patches/native-selection145.patch'
 with tempfile.TemporaryDirectory(prefix='selection145-baseline-') as d:
  dst=Path(d)/'web/sandbox.h';dst.parent.mkdir(parents=True);dst.write_bytes(header.read_bytes())
  subprocess.run(['patch','--batch','-R','-p1','-i',str(patch)],cwd=d,check=True,capture_output=True)
  baseline=dst.read_text();baselinehash=sha(dst)
 expected=json.loads((ROOT/'validation/source-reproduction144.json').read_text())['preparedEngineSources']['web/sandbox.h']
 assert baselinehash==expected,'Reconstructed baseline does not match released1.8.2'
 current=header.read_text()
 methods=body(current,'\tvoid prune_selection() {')+'\n'+normalize(current,'normalize_current145')+'\n'+normalize(baseline,'normalize_baseline145')
 template=ROOT/'tests/Selection145Harness.cpp.in';harness=out/'selection145.cpp';harness.write_text(template.read_text().replace('/* PRODUCTION_METHODS */',methods))
 tracked=[Path(__file__),template,patch,ROOT/'scripts/prepare_native.py',ROOT/'native/generated/wasm_backend.cpp',ROOT/'validation/source-reproduction144.json']
 tracked+=sorted(p for p in engine.rglob('*') if p.is_file() and p.suffix in {'.h','.hpp','.inc','.cpp','.c'})
 hashes={str(p.relative_to(ROOT)):sha(p) for p in tracked}
 cmd=['g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
 cmd+=['-I'+str(engine/d) for d in ('','ui','web')]+[str(harness),str(ROOT/'native/generated/wasm_backend.cpp'),'-o',str(out/'test')]
 start=time.monotonic();built=subprocess.run(cmd,capture_output=True,text=True);(out/'compile.log').write_text(built.stdout+built.stderr)
 if built.returncode:raise RuntimeError((built.stdout+built.stderr)[-10000:])
 r=subprocess.run([str(out/'test')],capture_output=True,text=True);print(r.stdout+r.stderr,end='')
 (out/'run.log').write_text(r.stdout+r.stderr)
 lines=[line[7:]for line in r.stdout.splitlines()if line.startswith('RESULT ')]
 stable=hashes=={str(p.relative_to(ROOT)):sha(p)for p in tracked}
 result=json.loads(lines[0])if len(lines)==1 else {}
 report={'passed':r.returncode==0 and result.get('passed',False) and stable,'build':145,'physicalAndroid':False,'sourceSha256':hashes,'baselineHeaderSha256':baselinehash,'harnessSha256':sha(harness),'binarySha256':sha(out/'test'),'result':result,'sourcesUnchangedDuringRun':stable,'seconds':round(time.monotonic()-start,3),'scope':__doc__,'limitations':['Native selection normalization and real native predicates on synthetic state. Does not execute full Android or native pointer/event loop.']}
 (ROOT/'validation/selection145.json').write_text(json.dumps(report,indent=2)+'\n')
 if not report['passed']:raise SystemExit(1)
 print('PASS validation/selection145.json')
if __name__=='__main__':main()
