#!/usr/bin/env python3
"""Validate full-footprint culling and authored atlas ordering without a GPU."""
from pathlib import Path
import hashlib,importlib.util,json,os,shlex,struct,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 out=ROOT/'build-native/stars162';out.mkdir(parents=True,exist_ok=True)
 recipe=ROOT/'tests/run_zoom_diagnosis157.py';spec=importlib.util.spec_from_file_location('fixture',recipe);fixture=importlib.util.module_from_spec(spec);spec.loader.exec_module(fixture)
 pack=out/'synthetic';fixture.fixtures(pack)
 (pack/'hd2/tileset/platform.dds.vr4').write_bytes(fixture.grp([(64,fixture.dds(64,0,0)),(64,fixture.dds(64,255,0x3186)),(64,fixture.dds(64,128,0x764f))]))
 dense=out/'dense';fixture.fixtures(dense)
 headers=b''.join(struct.pack('<IHH',4000,64,64)for _ in range(5));stars=struct.pack('<6H',0,0,0,0,8,8)*20000
 (dense/'hd2/parallax/star.spk').write_bytes(struct.pack('<II',5,48)+headers+stars)
 source=ROOT/'tests/native_stars162.cpp';exe=out/'stars162';flags=['-std=c++17','-O2','-g0','-pthread'];cxx=os.environ.get('CXX','g++')
 deps={Path(__file__).resolve(),source,recipe,ROOT/'patches/native-stars162.patch'}
 raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',str(source)],text=True,cwd=ROOT)
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):deps.add((ROOT/name).resolve())
 binding=lambda:{str(p.relative_to(ROOT)):sha(p)for p in sorted(deps)if p.is_relative_to(ROOT)}
 before=binding();build=subprocess.run([cxx,*flags,str(source),'-o',str(exe)],capture_output=True,text=True,cwd=ROOT);(out/'compile.log').write_text(build.stdout+build.stderr)
 if build.returncode:raise RuntimeError(build.stderr[-5000:])
 run=subprocess.run([exe,pack,dense],capture_output=True,text=True,timeout=120,cwd=ROOT);(out/'run.log').write_text(run.stdout+run.stderr)
 if run.returncode:raise RuntimeError(run.stdout[-2000:]+run.stderr[-4000:])
 result=json.loads(next(line[7:]for line in run.stdout.splitlines()if line.startswith('RESULT ')));assert result['passed'] and result['checks']>=36000
 assert before==binding(),'Sources changed during star validation'
 report=dict(build=162,passed=True,sourceSha256=before,executableSha256=sha(exe),logSha256=sha(out/'run.log'),syntheticInputSha256={str(p.relative_to(out)):sha(p)for directory in (pack,dense)for p in directory.rglob('*')if p.is_file()},result=result,limits=['Host geometry/order and production Terrain tests with a SceneSink recorder; no GPU raster or phone FPS claim.','Synthetic DDS/SPK fixtures, not original HD art.','Only current-frame fully opaque terrain is culled; black fog is deliberately not assumed to be an opaque overwrite.'])
 (ROOT/'validation/stars162.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
