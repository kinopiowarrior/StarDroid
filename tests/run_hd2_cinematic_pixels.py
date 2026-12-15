#!/usr/bin/env python3
"""Bounded-memory first/middle/last and reverse-seek checks for installed HD cinematics."""
import argparse, concurrent.futures, hashlib, json, subprocess, tempfile, time
from pathlib import Path
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
BINDINGS=['native/remastered/webm.h','native/remastered/webm_jni.cpp',
 'app/src/main/java/org/openbw/androidtest/Hd2Movie.java','vendor/libvpx-1.15.2.tar.gz',
 'third_party/libvpx/BUILD.json','scripts/build_vpx.py','tests/native_hd2_webm.cpp',
 'tests/run_hd2_cinematic_pixels.py']
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def run(args):
 out=args.output or Path(tempfile.mkdtemp(prefix='stardroid-cinematics-'));out.mkdir(parents=True,exist_ok=True)
 binary=out/'webm-test'
 before={name:sha(ROOT/name) for name in BINDINGS};library_hash=sha(args.vpx_library)
 subprocess.run(['g++','-std=c++17','-O2','-pthread','-I'+str(args.vpx_include),str(ROOT/'tests/native_hd2_webm.cpp'),str(args.vpx_library),'-o',str(binary)],check=True)
 files=sorted(args.assets.glob('*.webm'))
 if not files:raise RuntimeError('No cinematic WebM files found')
 def compare(item):
  index,path=item;started=time.monotonic()
  probe=subprocess.run(['ffprobe','-v','error','-select_streams','v:0','-show_packets','-show_entries',
   'format=duration:stream=width,height,pix_fmt,codec_name,profile,color_range,color_space:packet=pts_time',
   '-of','json',str(path)],check=True,capture_output=True,text=True)
  meta=json.loads(probe.stdout);stream=meta['streams'][0];w,h=stream['width'],stream['height']
  times=[round(float(p['pts_time'])*1000) for p in meta['packets']];selected=[0,len(times)//2,len(times)-1]
  native_output=out/f'frames-{index}.raw'
  native=subprocess.run([str(binary),str(path),str(native_output),*[str(times[i]) for i in selected],str(times[0])],capture_output=True,text=True,timeout=240)
  result={'name':path.name,'fileSha256':sha(path),'bytes':path.stat().st_size,'codec':stream['codec_name'],
   'profile':stream.get('profile'),'width':w,'height':h,'videoPackets':len(times),
   'selectedFrameIndices':selected,'selectedTimestampsMs':[times[i] for i in selected],
   'containerDurationMs':round(float(meta['format']['duration'])*1000),'passed':native.returncode==0}
  if native.returncode:
   result['error']=native.stderr;return result
  ow,oh,duration,interval=map(int,native.stdout.split()[:4]);result.update(nativeDurationMs=duration,nativeIntervalMs=interval)
  packed=np.frombuffer(native_output.read_bytes(),dtype='<u4').reshape(4,oh,ow);native_output.unlink()
  actual=np.stack([(packed>>16)&255,(packed>>8)&255,packed&255,packed>>24],axis=3).astype(np.int16)
  planar=stream['pix_fmt']=='yuv420p'
  # select keeps only three output frames, while decoding sequentially through
  # the stream. It avoids storing hundreds of seconds of full-resolution video.
  expression='+'.join(f'eq(n\\,{i})' for i in selected)
  cmd=['ffmpeg','-v','error','-threads','1','-c:v','libvpx-vp9' if stream['codec_name']=='vp9' else 'libvpx',
   '-i',str(path),'-an','-sn','-vf','select='+expression,'-fps_mode','passthrough','-frames:v','3',
   '-f','rawvideo','-pix_fmt','yuva420p' if planar else 'rgba','-']
  reference=subprocess.run(cmd,capture_output=True,check=True,timeout=240)
  if planar:
   cw,ch=(w+1)//2,(h+1)//2;frame_bytes=w*h*2+cw*ch*2
   data=np.frombuffer(reference.stdout,dtype=np.uint8).reshape(-1,frame_bytes)
   if len(data)!=3:raise RuntimeError('Reference did not emit exactly three frames')
   y=data[:,:w*h].reshape(-1,h,w).astype(float)
   u=data[:,w*h:w*h+cw*ch].reshape(-1,ch,cw).repeat(2,1).repeat(2,2)[:,:h,:w].astype(float)-128
   v=data[:,w*h+cw*ch:w*h+cw*ch*2].reshape(-1,ch,cw).repeat(2,1).repeat(2,2)[:,:h,:w].astype(float)-128
   alpha=data[:,w*h+cw*ch*2:].reshape(-1,h,w)
   full=stream.get('color_range')=='pc';bt709=stream.get('color_space')=='bt709'
   if not full:y=(y-16)*255/219;u=u*255/224;v=v*255/224
   r=y+(1.5748 if bt709 else 1.402)*v
   g=y-(.187324 if bt709 else .344136)*u-(.468124 if bt709 else .714136)*v
   b=y+(1.8556 if bt709 else 1.772)*u
   expected=np.stack([r,g,b,alpha],axis=3).round().clip(0,255).astype(np.int16)
  else:expected=np.frombuffer(reference.stdout,dtype=np.uint8).reshape(3,h,w,4).astype(np.int16)
  if (ow,oh)!=(w,h):expected=expected[:,np.arange(oh)*h//oh][:,:,np.arange(ow)*w//ow]
  diff=np.abs(actual[:3]-expected);rgb=int(diff[:,:,:,:3].max());alpha=int(diff[:,:,:,3].max())
  reverse=bool(np.array_equal(actual[0],actual[3]))
  result.update(maxRgbDifference=rgb,maxAlphaDifference=alpha,backwardSeekExact=reverse,
    passed=rgb<=4 and alpha==0 and reverse,seconds=round(time.monotonic()-started,3))
  print(json.dumps({'clip':path.name,'passed':result['passed'],'rgb':rgb,'alpha':alpha,'seconds':result['seconds']}),flush=True)
  return result
 with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:results=list(pool.map(compare,enumerate(files)))
 stable=all(sha(ROOT/name)==digest for name,digest in before.items()) and sha(args.vpx_library)==library_hash
 report={'passed':stable and all(r['passed'] for r in results),'videos':len(results),
   'selectedFramesCompared':len(results)*4,'maxRgbDifference':max(r.get('maxRgbDifference',0) for r in results),
   'maxAlphaDifference':max(r.get('maxAlphaDifference',0) for r in results),'backwardSeeksExact':sum(r.get('backwardSeekExact',False) for r in results),
   'sourcesUnchangedDuringRun':stable,'physicalAndroidTested':False,'codecLibrarySha256':library_hash,
   'sourceSha256':before,'clips':results,'failures':[r for r in results if not r['passed']],
   'limits':['The production software WebM decoder is exercised on host using the pinned library also built for Android.',
    'YUV reference planes are independently converted with nearest chroma sampling; physical phone playback/performance and original audio alignment are separate checks.']}
 if args.report:args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps({k:v for k,v in report.items() if k not in ['clips','sourceSha256']}))
 return 0 if report['passed'] else 1
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--assets',required=True,type=Path);p.add_argument('--vpx-include',required=True,type=Path);p.add_argument('--vpx-library',required=True,type=Path);p.add_argument('--output',type=Path);p.add_argument('--report',type=Path);raise SystemExit(run(p.parse_args()))
