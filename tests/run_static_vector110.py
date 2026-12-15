#!/usr/bin/env python3
"""Optimized GCC/Clang ASan+UBSan checks of native iterator and control-prefix paths."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,re,shutil,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--clang',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/static-vector110');p.add_argument('--report',type=Path,default=ROOT/'validation/static-vector110.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 tracked=[Path(__file__),ROOT/'tests/native_static_vector110.cpp',ROOT/'native/replay.h',*sorted((ROOT/'native-engine').glob('*.h'))]
 before={p.relative_to(ROOT).as_posix():sha(p) for p in tracked};need='ENGINE=110;' in (ROOT/'native/replay.h').read_text();assert need
 text=(ROOT/'native-engine/actions.h').read_text();methods=[]
 for name in ('control_group_prefix109','control_group_put109'):
  found=re.search(r'\tstatic [^\n]*\b'+name+r'\([^\n]*\) \{.*?\n\t\}',text,re.S);assert found,name;methods.append(found.group(0))
 generated=out/'iterator_helpers110.h';generated.write_text('struct iterator_helpers110 {\nusing unit_id=bwgame::unit_id;template<class T,size_t N>using static_vector=bwgame::static_vector<T,N>;\n'+'\n'.join(methods)+'\n};\n')
 gcc=Path(shutil.which('g++')).resolve();clang=a.clang.resolve();inputs={str(p):sha(p) for p in (gcc,clang)};steps=[];binaries={}
 def run(name,cmd):
  started=time.monotonic();r=subprocess.run(list(map(str,cmd)),env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1:print_stacktrace=1'),stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True);log=out/(name+'.log');log.write_text(r.stdout);row=dict(name=name,command=list(map(str,cmd)),exitCode=r.returncode,passed=r.returncode==0,seconds=round(time.monotonic()-started,3),logSha256=sha(log))
  for line in r.stdout.splitlines():
   if line.startswith('RESULT '):row['summary']=json.loads(line[7:])
  steps.append(row);print(name,r.returncode,flush=True)
  if r.returncode:print(r.stdout[-6000:],flush=True)
  return r.returncode==0
 okay=True
 for name,compiler in [('gcc',gcc),('clang',clang)]:
  exe=out/('iterator-'+name);flags=['-std=c++17','-O2','-g','-fno-omit-frame-pointer','-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie']
  if name=='clang':flags += ['--driver-mode=g++','--target=x86_64-linux-gnu','--gcc-toolchain=/usr','-fno-sanitize-link-runtime','-Werror=return-stack-address']
  cmd=[compiler,*flags,'-I'+str(ROOT/'native-engine'),'-I'+str(out),ROOT/'tests/native_static_vector110.cpp','-o',exe]
  if name=='clang':cmd+=['-lasan','-lubsan']
  if not run('compile-'+name,cmd):okay=False;break
  binaries[str(exe)]=sha(exe)
  if not run('run-'+name,[exe]):okay=False;break
 stable=all(sha(ROOT/n)==h for n,h in before.items());unchanged=all(sha(n)==h for n,h in inputs.items())
 report=dict(build=110,passed=okay and stable and unchanged,subsystemOnly=True,sourceSha256=before,inputSha256=inputs,generatedInputSha256={str(generated):sha(generated)},binarySha256=binaries,sourcesUnchangedDuringRun=stable,inputsUnchangedDuringRun=unchanged,steps=steps,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),scope='Real native static_vector, unit_id and iterator-range classes; production numbered-group prefix/put methods extracted verbatim and source-pinned. Optimized GCC and Clang host binaries with address and undefined-behavior sanitizers. Separate original-map/current engine gates cover complete action/runtime behavior.',limits=['Host sanitizer checks, not Android execution.','LeakSanitizer is disabled because this runtime uses ptrace; AddressSanitizer and UndefinedBehaviorSanitizer remain enabled.'])
 a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
