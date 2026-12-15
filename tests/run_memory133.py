#!/usr/bin/env python3
"""Compare delivered 1.7.0 and current memory lifecycle using actual GLES/assets."""
import argparse,hashlib,json,os,shlex,shutil,subprocess,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
WRAPPED=('glGenTextures','glDeleteTextures','glActiveTexture','glBindTexture','glTexImage2D')
def sha(path):
 h=hashlib.sha256()
 with path.open('rb')as f:
  for chunk in iter(lambda:f.read(4*1024*1024),b''):h.update(chunk)
 return h.hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['baseline-root','ndk','pack','work','report']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--sanitize',action='store_true');a=p.parse_args();a.work=a.work.resolve();a.work.mkdir(parents=True,exist_ok=True);inc=a.work/'include'
 for name in ['EGL','GLES2','GLES3','KHR']:shutil.copytree(a.ndk/'toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'/name,inc/name,dirs_exist_ok=True)
 cxx=os.environ.get('CXX','g++');dependencies={Path(__file__).resolve()};builds=[]
 for name,root in [('baseline',a.baseline_root.resolve()),('candidate',ROOT)]:
  flags=['-std=c++17','-g0','-pthread','-DUSE_OZONE','-I'+str(root),'-I'+str(inc)]+(['-DMEMORY133_BASELINE']if name=='baseline'else[])
  units=[ROOT/'tests/native_memory133.cpp',root/'native/gpu_renderer.cpp'];raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',*units],text=True,cwd=ROOT)
  for line in raw.replace('\\\n',' ').splitlines():
   for path in shlex.split(line.partition(':')[2]):dependencies.add((ROOT/path).resolve())
  builds.append((name,flags,units))
 def binding():
  project={};baseline={};external={}
  for path in sorted(dependencies):
   digest=sha(path)
   if path.is_relative_to(ROOT):project[str(path.relative_to(ROOT))]=digest
   elif path.is_relative_to(a.baseline_root.resolve()):baseline[str(path.relative_to(a.baseline_root.resolve()))]=digest
   else:external[str(path)]=digest
  return {'sourceSha256':project,'baselineSourceSha256':baseline,'externalHeaderSha256':external}
 def assets():return {str(path.relative_to(a.pack)):sha(path)for path in sorted(a.pack.rglob('*'))if path.is_file()}
 before=binding();inputs=assets();runs=[]
 for name,flags,units in builds:
  for mode,opt in [('optimized',['-O2'])]+([('asan-ubsan',['-O1','-fno-omit-frame-pointer','-fsanitize=address,undefined'])]if name=='candidate'and a.sanitize else[]):
   exe=a.work/(name+'-'+mode);start=time.monotonic();compile=subprocess.run([cxx,*flags,*opt,*units,'-Wl,'+','.join('--wrap='+n for n in WRAPPED),'-l:libGL.so.1','-l:libEGL.so.1','-o',exe],cwd=ROOT,text=True,capture_output=True);exe.with_suffix('.compile.log').write_text(compile.stdout+compile.stderr)
   if compile.returncode:raise RuntimeError(compile.stderr[-6000:])
   output=subprocess.run([exe,a.pack.resolve()],cwd=ROOT,text=True,capture_output=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',ASAN_OPTIONS='detect_leaks=0:halt_on_error=1',UBSAN_OPTIONS='halt_on_error=1'),timeout=600);exe.with_suffix('.log').write_text(output.stdout+output.stderr);print(output.stdout,flush=True)
   if output.returncode:raise RuntimeError(output.stderr[-6000:])
   result=json.loads(next(line[7:]for line in output.stdout.splitlines()if line.startswith('RESULT ')));assert result['passed'];states=[json.loads(line[6:])for line in output.stdout.splitlines()if line.startswith('STATE ')];budget=[json.loads(line[7:])for line in output.stdout.splitlines()if line.startswith('BUDGET ')];runs.append({'revision':name,'mode':mode,'seconds':time.monotonic()-start,'result':result,'states':states,'budgets':budget,'executableSha256':sha(exe),'logSha256':sha(exe.with_suffix('.log'))})
 assert before==binding(),'Source changed during memory validation';assert inputs==assets(),'Actual graphics inputs changed during validation'
 old=next(s for r in runs if r['revision']=='baseline' for s in r['states']if s['name']=='classic-after-hd');new=next(s for r in runs if r['revision']=='candidate'and r['mode']=='optimized'for s in r['states']if s['name']=='classic-after-hd')
 assert old['decodedBytes']>0 and old['mappedCount']>0,'Baseline did not reproduce retained HD cache'
 assert new['decodedBytes']==new['decodedEntries']==new['mappedBytes']==new['mappedCount']==new['gpuHdAssetBytes']==new['gpuHdStagingBytes']==new['gpuHdResourceBytes']==0
 assert 0<new['glTextureBytes']<old['glTextureBytes'],'Classic GPU target did not remain while HD allocation fell'
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps({'passed':True,**before,'assetSha256':inputs,'assetsVerifiedBeforeAndAfter':True,'runs':runs,'classicTransition':{'baseline':old,'candidate':new,'releasedGlTextureBytes':old['glTextureBytes']-new['glTextureBytes']},'scope':'Real Mesa GLES and imported assets. Component cache counters and tracked texture storage are not whole-process resident memory or driver overhead. Classic keeps its 1x GPU framebuffer. Oracle readbacks exist only for validation; no phone FPS or physical Android lifecycle claim.'},indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
