#!/usr/bin/env python3
"""Build pinned VP8/VP9 decoders: baseline Neon on ARM64, portable C elsewhere."""
from pathlib import Path
import argparse,fcntl,hashlib,json,os,re,shutil,subprocess,tarfile,tempfile
ROOT=Path(__file__).resolve().parents[1]

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def audit_configuration(abi,stage,symbols):
 # ARMv8.0 Advanced SIMD is part of the Android arm64-v8a ABI. Optional
 # extensions must stay disabled because this build has no runtime dispatch.
 config=(stage/'vpx_config.h').read_text()
 macros={name:int(value) for name,value in re.findall(r'^#define (\w+) ([01])$',config,re.M)}
 if abi=='arm64-v8a':
  expected={'VPX_ARCH_AARCH64':1,'HAVE_NEON':1,'HAVE_NEON_DOTPROD':0,'HAVE_NEON_I8MM':0,'HAVE_SVE':0,'HAVE_SVE2':0,'CONFIG_RUNTIME_CPU_DETECT':0}
  if any(macros.get(k)!=v for k,v in expected.items()):raise RuntimeError('Unsafe ARM64 libvpx configuration')
  dispatch='\n'.join((stage/name).read_text() for name in ('vp8_rtcd.h','vp9_rtcd.h','vpx_dsp_rtcd.h'))
  if not re.search(r'^#define \w+ \w+_neon$',dispatch,re.M) or not re.search(r' [Tt] \w+_neon\b',symbols):
   raise RuntimeError('ARM64 libvpx Neon dispatch missing')
  return {'architecture':'arm64-v8a','baselineIsa':'armv8-a','neon':True,'optionalExtensions':False,'runtimeCpuDetect':False}
 if macros.get('HAVE_NEON',0)!=0:raise RuntimeError('Unexpected Neon configuration')
 return {'architecture':'generic C','neon':False,'runtimeCpuDetect':False}

def prepare_source():
 plan=json.loads((ROOT/'third_party/libvpx/BUILD.json').read_text());archive=ROOT/plan['archive']
 if sha(archive)!=plan['sha256']:raise RuntimeError('Pinned libvpx archive hash mismatch')
 source=ROOT/'build-native/libvpx-source';source.parent.mkdir(parents=True,exist_ok=True)
 with (source.parent/'libvpx-source.lock').open('a') as lock:
  fcntl.flock(lock,fcntl.LOCK_EX)
  with tarfile.open(archive) as t:
   for m in t:
    p=Path(m.name)
    if p.is_absolute() or '..' in p.parts or p.parts[0]!='libvpx-1.15.2':raise RuntimeError('Unsafe libvpx source archive path')
    if len(p.parts)==1:continue
    target=source.joinpath(*p.parts[1:])
    if m.isdir():target.mkdir(parents=True,exist_ok=True)
    elif m.isfile():
     data=t.extractfile(m).read()
     if not target.is_file() or target.read_bytes()!=data:
      target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(data)
     target.chmod(m.mode&0o777)
    else:raise RuntimeError('Unexpected link in libvpx source archive')
 return source,plan

def build_vpx(abi,tools=None,output=None):
 source,plan=prepare_source();out=Path(output) if output else ROOT/'build-native/libvpx'/abi
 out.mkdir(parents=True,exist_ok=True);env=os.environ.copy()
 if abi=='host':
  for name,value in [('CC','gcc'),('CXX','g++'),('AR','ar'),('LD','gcc'),('NM','nm'),('STRIP','strip')]:env[name]=shutil.which(value) or value
 else:
  triple={'arm64-v8a':'aarch64-linux-android','x86_64':'x86_64-linux-android'}[abi]
  tools=Path(tools or os.environ.get('STARDROID_ANDROID_TOOLS',ROOT/'.tools')).resolve()
  binary=tools/'android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin'
  for name,value in [('CC',triple+'26-clang'),('CXX',triple+'26-clang++'),('AR','llvm-ar'),('LD',triple+'26-clang'),('NM','llvm-nm'),('STRIP','llvm-strip')]:env[name]=str(binary/value)
 target='arm64-android-gcc' if abi=='arm64-v8a' else 'generic-gnu'
 flags=['--target='+target,'--enable-pic','--disable-examples','--disable-tools','--disable-docs','--disable-unit-tests','--disable-vp8-encoder','--enable-vp8-decoder','--disable-vp9-encoder','--enable-vp9-decoder','--disable-vp9-highbitdepth','--disable-shared','--enable-static','--disable-runtime-cpu-detect','--disable-webm-io','--disable-libyuv']
 if abi=='arm64-v8a':
  env['AS']=env['CC']+' -c'
  flags+=['--enable-neon','--disable-neon-dotprod','--disable-neon-i8mm','--disable-sve','--disable-sve2']
 receipt=out/'build-receipt.json';library=out/'libvpx.a'
 inputs={'abi':abi,'archiveSha256':plan['sha256'],'buildScriptSha256':sha(Path(__file__)),'flags':flags,'compiler':env['CC'],'compilerVersion':subprocess.check_output([env['CC'],'--version'],text=True).splitlines()[0]}
 if receipt.is_file() and library.is_file():
  previous=json.loads(receipt.read_text())
  if previous.get('inputs')==inputs and previous.get('sha256')==sha(library):return source,library
 # libvpx makefiles can retain an old archive after a configuration change.
 # Rebuild in a fresh directory, then atomically replace only our output file.
 with tempfile.TemporaryDirectory(prefix='.vpx-'+abi+'-',dir=out.parent) as temporary:
  stage=Path(temporary)
  try:
   with (stage/'configure.log').open('w') as log:
    subprocess.run([str(source/'configure'),*flags],cwd=stage,env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
   with (stage/'make.log').open('w') as log:
    subprocess.run(['make','-j4','libvpx.a'],cwd=stage,env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
   symbols=subprocess.check_output([env['NM'],'-g','--defined-only',stage/'libvpx.a'],text=True)
   if not all(' '+name in symbols for name in ('vpx_codec_vp8_dx','vpx_codec_vp9_dx')):
    raise RuntimeError('Required VP8/VP9 decoder export missing')
   configuration=audit_configuration(abi,stage,symbols)
   pending=out/'libvpx.a.pending';shutil.copyfile(stage/'libvpx.a',pending);pending.replace(library)
  finally:
   for name in ('configure.log','make.log','vpx_config.h','config.mk','vp8_rtcd.h','vp9_rtcd.h','vpx_dsp_rtcd.h','libs-'+target+'.mk'):
    if (stage/name).is_file():shutil.copyfile(stage/name,out/name)
 receipt.write_text(json.dumps({'passed':True,'inputs':inputs,'configuration':configuration,'sha256':sha(library),'bytes':library.stat().st_size},indent=2)+'\n')
 return source,library

if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('abi',choices=['host','arm64-v8a','x86_64']);p.add_argument('--tools',type=Path);p.add_argument('--output',type=Path);args=p.parse_args()
 source,library=build_vpx(args.abi,args.tools,args.output);print(json.dumps({'headers':str(source),'library':str(library),'sha256':sha(library)}))
