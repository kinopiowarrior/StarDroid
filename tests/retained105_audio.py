#!/usr/bin/env python3
"""Validate WAV decoding against FFmpeg's independent decoders and original map clips.

Original map audio remains outside the source tree. Generated recordings are
integer CC0 test signals. FFmpeg is a test oracle only, never a runtime dependency.
"""
from pathlib import Path
import argparse,array,ctypes,ctypes.util,datetime,hashlib,json,os,re,struct,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--inventory',type=Path,required=True)
p.add_argument('--work',type=Path,default=ROOT/'build-native/retained105-audio')
p.add_argument('--skip-build',action='store_true')
p.add_argument('--compile-lock',type=Path)
p.add_argument('--extra-wav',type=Path,action='append',default=[],help='Additional unchanged extracted original WAV to compare')
a=p.parse_args();out=a.work.resolve();out.mkdir(parents=True,exist_ok=True)
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def label(p):return os.path.relpath(p,ROOT)
tracked=[ROOT/'app/build.gradle',ROOT/'native/audio.h',ROOT/'native/gsm_wav49.h',ROOT/'tests/native_audio102.cpp',ROOT/'tests/native_audio92.cpp',Path(__file__),ROOT/'vendor/stb/stb_vorbis.c',*[x for x in (ROOT/'vendor/libgsm').rglob('*') if x.is_file()],*[x for x in (ROOT/'tests/fixtures/audio102').rglob('*') if x.is_file()]]
def snapshot():return {label(p):sha(p) for p in tracked}
before=snapshot();inputs={str(a.inventory.resolve()):sha(a.inventory)};commands=[];results=[]
def run(cmd,log,env=None):
 cmd=list(map(str,cmd))
 if a.compile_lock and cmd[0]=='g++':cmd=['flock',str(a.compile_lock),*cmd]
 commands.append(cmd);r=subprocess.run(cmd,cwd=ROOT,text=True,capture_output=True,timeout=240,env=env);path=out/(log+'.log');path.write_text(r.stdout+r.stderr)
 if r.returncode:raise RuntimeError(log+': '+(r.stdout+r.stderr)[-2000:])
 return r,path
binary=out/'native-audio102';san=out/'native-audio102-asan'
if not a.skip_build:
 run(['g++','-std=c++17','-O2','-pthread',ROOT/'tests/native_audio102.cpp','-o',binary],'compile')
 run(['g++','-std=c++17','-O1','-g1','-pthread','-fsanitize=address,undefined','-fno-omit-frame-pointer',ROOT/'tests/native_audio102.cpp','-o',san],'compile-asan')
env=os.environ.copy();env['ASAN_OPTIONS']='detect_leaks=0:halt_on_error=1';env['UBSAN_OPTIONS']='halt_on_error=1'
for name,exe in [('native',binary),('asan-ubsan',san)]:
 r,log=run([exe,'--selftest'],name,env if exe==san else None);match=re.search(r'PASS (\d+) audio102 checks',r.stdout);assert match
 results.append({'name':name,'passed':True,'checks':int(match.group(1)),'binary':str(exe),'binarySha256':sha(exe),'log':str(log),'logSha256':sha(log)})
# A portable, deterministic original waveform exercises predictor changes,
# channel separation, signs, clipping edges and odd sample counts.
s16=out/'original-stereo.s16';s16.write_bytes(b''.join(struct.pack('<hh',((i*97)%50001)-25000,((i*173+11)%50001)-25000) for i in range(4213)))
mono=out/'original-mono.s16';mono.write_bytes(b''.join(struct.pack('<h',((i*97)%50001)-25000) for i in range(4213)))
cases=[]
for channels,pcm in [(1,mono),(2,s16)]:
 for codec in ['pcm_u8','pcm_s16le','pcm_s24le','pcm_s32le','pcm_f32le','pcm_f64le','pcm_alaw','pcm_mulaw','adpcm_ima_wav','adpcm_ms']:
  dest=out/f'{codec}-{channels}.wav';run(['ffmpeg','-v','error','-f','s16le','-ar','22050','-ac',channels,'-i',pcm,'-c:a',codec,'-map_metadata','-1','-fflags','+bitexact','-flags:a','+bitexact','-y',dest],f'encode-{codec}-{channels}')
  cases.append({'name':f'generated-{codec}-{channels}','path':dest,'codec':codec,'source':'CC0 generated integer signal'})
gsm=ROOT/'tests/fixtures/audio102/gsm610-original-tone.wav';cases.append({'name':'canonical-original-gsm49','path':gsm,'codec':'gsm_ms','source':'CC0 original fixture'})
# G.711 table domains, including both signed-zero encodings.
for code in [6,7]:
 for channels in [1,2]:
  payload=bytes(range(256))*channels;fmt=struct.pack('<HHIIHH',code,channels,8000,8000*channels,channels,8)
  content=b'WAVEfmt '+struct.pack('<I',len(fmt))+fmt+b'data'+struct.pack('<I',len(payload))+payload
  dest=out/f'g711-all-codes-{code}-{channels}.wav';dest.write_bytes(b'RIFF'+struct.pack('<I',len(content))+content)
  cases.append({'name':dest.stem,'path':dest,'codec':'pcm_alaw' if code==6 else 'pcm_mulaw','source':'All256 G.711 byte values'})
inv=json.loads(a.inventory.read_text());corpus_refs=[];unique={}
for m in inv['maps']:
 for r in m['references']:
  f=r.get('format',{});asset=r.get('mapAsset',{})
  if asset.get('status')!='read' or not(f.get('codec')==49 or f.get('truncatedChunk')):continue
  path=Path(asset['path']);assert sha(path)==asset['sha256'];inputs[str(path)]=asset['sha256']
  ref={'map':m['filename'],'stringId':r['stringId'],'input':str(path),'inputSha256':asset['sha256'],'codec':f.get('codec'),'trailingChunk':bool(f.get('truncatedChunk'))};corpus_refs.append(ref)
  unique.setdefault(asset['sha256'],{'name':'corpus-'+asset['sha256'][:16],'path':path,'codec':'gsm_ms' if f.get('codec')==49 else None,'source':'Unchanged original map recording','container':f})
for path in a.extra_wav:
 path=path.resolve();digest=sha(path);inputs[str(path)]=digest
 if digest not in unique:
  corpus_refs.append({'map':'Additional original extracted audio','stringId':None,'input':str(path),'inputSha256':digest,'codec':1,'trailingChunk':False})
  unique[digest]={'name':'corpus-'+digest[:16],'path':path,'codec':None,'source':'Unchanged recovered original MPQ recording'}
cases+=list(unique.values())
# libsndfile follows the reference IMA shift/add rounding retained by the app;
# FFmpeg uses a multiply-rounding variant, so it is not the IMA bit-exact oracle.
class SFInfo(ctypes.Structure):
 _fields_=[('frames',ctypes.c_int64),('samplerate',ctypes.c_int),('channels',ctypes.c_int),('format',ctypes.c_int),('sections',ctypes.c_int),('seekable',ctypes.c_int)]
sf=ctypes.CDLL(ctypes.util.find_library('sndfile'));sf.sf_open.argtypes=[ctypes.c_char_p,ctypes.c_int,ctypes.POINTER(SFInfo)];sf.sf_open.restype=ctypes.c_void_p;sf.sf_readf_float.argtypes=[ctypes.c_void_p,ctypes.POINTER(ctypes.c_float),ctypes.c_int64];sf.sf_readf_float.restype=ctypes.c_int64;sf.sf_close.argtypes=[ctypes.c_void_p];sf.sf_version_string.restype=ctypes.c_char_p
comparisons=[]
for index,case in enumerate(cases):
 src=case['path'];inputs[str(src)]=sha(src);ours=out/(case['name']+'.native.f32');reference=out/(case['name']+'.reference.f32')
 r,nlog=run([binary,src,ours],'decode-'+case['name']);info=json.loads(r.stdout)
 cmd=['ffmpeg','-v','error']
 if case['codec']=='gsm_ms':cmd+=['-c:a','gsm_ms'] # explicit independent FFmpeg decoder, not libgsm
 cmd+=['-i',src,'-f','f32le','-y',reference]
 if case['codec']=='adpcm_ima_wav':
  si=SFInfo();handle=sf.sf_open(os.fsencode(src),0x10,ctypes.byref(si));assert handle
  try:
   buf=(ctypes.c_float*(si.frames*si.channels))();frames=sf.sf_readf_float(handle,buf,si.frames);assert frames==si.frames
   reference.write_bytes(bytes(buf))
  finally:sf.sf_close(handle)
  rlog=out/('oracle-'+case['name']+'.log');rlog.write_text(sf.sf_version_string().decode()+f' sf_readf_float frames={frames}, channels={si.channels}\n')
 else:rr,rlog=run(cmd,'oracle-'+case['name'])
 x=ours.read_bytes();y=reference.read_bytes();assert len(x)==info['samples']*4
 # libgsm honors a valid fact count; FFmpeg emits encoded block padding.
 padding=(len(y)-len(x))//4
 if len(y)<len(x) or y[:len(x)]!=x:
  xx=array.array('f',x);yy=array.array('f',y[:len(x)]);delta=max((abs(u-v) for u,v in zip(xx,yy)),default=0)
  raise RuntimeError(case['name']+f': sample comparison failed native={len(x)//4}, reference={len(y)//4}, maxDifference={delta}')
 pad_limit=0
 raw=src.read_bytes();pos=12
 while pos+8<=len(raw):
  n=struct.unpack_from('<I',raw,pos+4)[0]
  if raw[pos:pos+4]==b'fmt ' and n>=20 and struct.unpack_from('<H',raw,pos+8)[0] in (2,17,49):pad_limit=struct.unpack_from('<H',raw,pos+26)[0]*info['channels'];break
  pos+=8+n+(n&1)
 assert padding==0 or 0<=padding<pad_limit, (case['name'],'unexpected output padding',padding,pad_limit)
 item={'name':case['name'],'passed':True,'source':case['source'],'input':str(src),'inputSha256':sha(src),**info,'exactSamplesCompared':len(x)//4,'referencePaddingFrames':padding//info['channels'],'oracle':'libsndfile' if case['codec']=='adpcm_ima_wav' else 'FFmpeg','outputSha256':sha(ours),'referenceSha256':sha(reference),'output':str(ours),'reference':str(reference),'nativeLog':str(nlog),'nativeLogSha256':sha(nlog),'referenceLog':str(rlog),'referenceLogSha256':sha(rlog)};comparisons.append(item)
 print(f'PASS {case["name"]}: {len(x)//4} exact float samples, padding={padding}',flush=True)
# Retain all original Ogg clips and earlier PCM/IMA/mixer malformed tests.
ogg=[]
for m in inv['maps']:
 for r in m['references']:
  if r.get('mapAsset',{}).get('status')=='read' and r.get('format',{}).get('container')=='Ogg':
   path=Path(r['mapAsset']['path']);data=path.read_bytes();
   # The historical gate requires mono and stereo. Keep up to24 distinct recordings.
   if sha(path) not in {sha(q) for q in ogg}:ogg.append(path)
   if len(ogg)>=24:break
 if len(ogg)>=24:break
# The older suite requires real mono/stereo Vorbis streams. When the caller
# supplies no original Ogg inventory, generate them from the same CC0 signals.
if not ogg:
 for channels,pcm in [(1,mono),(2,s16)]:
  dest=out/f'generated-vorbis-{channels}.ogg'
  run(['ffmpeg','-v','error','-f','s16le','-ar','22050','-ac',channels,'-i',pcm,'-c:a','libvorbis','-map_metadata','-1','-fflags','+bitexact','-flags:a','+bitexact','-y',dest],f'encode-vorbis-{channels}')
  ogg.append(dest)
retained=out/'native-audio92';run(['g++','-std=c++17','-O1','-pthread',ROOT/'tests/native_audio92.cpp','-o',retained],'compile-retained')
r,log=run([retained,*ogg],'retained-audio92');results.append({'name':'retained-audio92','passed':True,'binary':str(retained),'binarySha256':sha(retained),'log':str(log),'logSha256':sha(log),'stdout':r.stdout})
for path in ogg:inputs[str(path)]=sha(path)
report={'build':105,'testedBuild':105,'retainedSuiteBuild':102,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':before==snapshot() and all(sha(p)==h for p,h in inputs.items()),'sourcesUnchangedDuringRun':before==snapshot(),'inputsUnchangedDuringRun':all(sha(p)==h for p,h in inputs.items()),'sourceSha256':before,'inputSha256':inputs,'binary':str(binary),'binarySha256':sha(binary),'sanitizerBinary':str(san),'sanitizerBinarySha256':sha(san),'commands':commands,'results':results,'comparisons':comparisons,'corpusReferences':corpus_refs,'counts':{'originalMapAudioReferences':len(corpus_refs),'uniqueOriginalClips':len(unique),'gsm49References':sum(x['codec']==49 for x in corpus_refs),'trailingChunkReferences':sum(x['trailingChunk'] for x in corpus_refs),'independentDecodeComparisons':len(comparisons),'exactFloatSamplesCompared':sum(x['exactSamplesCompared'] for x in comparisons),'selftestChecks':results[0]['checks'],'sanitizerChecks':results[1]['checks'],'retainedOggClips':len(ogg),'generatedOggClips':sum(q.name.startswith('generated-vorbis-') for q in ogg)},'libsndfileVersion':sf.sf_version_string().decode(),'ffmpegVersion':subprocess.run(['ffmpeg','-version'],capture_output=True,text=True).stdout.splitlines()[0],'limits':['Host native decode/mix; physical Android speaker output not claimed','Truncated audio payloads remain rejected; only optional trailing metadata damage is ignored','Fact can trim compressed block padding, never grow output','MP3/other unimplemented WAV codecs remain rejected','Original audio bytes not bundled with source; only the original CC0 tone is included','This retained run uses generated/CC0 signals; the earlier extracted original-map inventory is not promoted to current evidence']}
(ROOT/'validation/audio-retained105.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report['counts'],indent=2));assert report['passed']
