#!/usr/bin/env python3
"""Compare bundled VP8/VP9/WebM presentation against FFmpeg, including alpha and backward seeks."""
import argparse,concurrent.futures,hashlib,json,subprocess,tempfile,shutil
from pathlib import Path
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--assets',required=True,type=Path);p.add_argument('--vpx-include',required=True,type=Path);p.add_argument('--vpx-library',required=True,type=Path);p.add_argument('--output',type=Path);p.add_argument('--report',type=Path);a=p.parse_args()
 out=a.output or Path(tempfile.mkdtemp(prefix='stardroid-webm-'));out.mkdir(parents=True,exist_ok=True);binary=out/'webm-test'
 subprocess.run(['g++','-std=c++17','-O2','-pthread','-I'+str(a.vpx_include),str(ROOT/'tests/native_hd2_webm.cpp'),str(a.vpx_library),'-o',str(binary)],check=True)
 files=sorted([*(a.assets/'HD2/portrait').rglob('*.webm'),*(a.assets/'HD2/glue').rglob('*.webm')])
 def run(item):
  n,path=item
  probe=subprocess.run(['ffprobe','-v','error','-show_entries','stream=width,height,pix_fmt,codec_name,profile,color_range,color_space:frame=best_effort_timestamp_time','-of','json',str(path)],check=True,capture_output=True,text=True)
  meta=json.loads(probe.stdout);stream=meta['streams'][0];w,h=stream['width'],stream['height'];times=[round(float(f['best_effort_timestamp_time'])*1000) for f in meta['frames']];indices=[0,len(times)//2,len(times)-1,0]
  target=out/f'{n}.rgba'
  native=subprocess.run([str(binary),str(path),str(target),*[str(times[i]) for i in indices]],capture_output=True,text=True)
  result={'path':str(path.relative_to(a.assets)),'passed':native.returncode==0,'frames':len(times),'profile':stream.get('profile')}
  if native.returncode:result['error']=native.stderr;return result
  ow,oh=map(int,native.stdout.split()[:2])
  actual=np.frombuffer(target.read_bytes(),dtype='<u4').reshape(4,oh,ow);target.unlink()
  actual=np.stack([(actual>>16)&255,(actual>>8)&255,actual&255,actual>>24],axis=3).astype(np.int16)
  planar=stream['pix_fmt']=='yuv420p'
  reference=subprocess.run(['ffmpeg','-v','error','-threads','1','-c:v','libvpx-vp9' if stream['codec_name']=='vp9' else 'libvpx','-i',str(path),'-f','rawvideo','-pix_fmt','yuva420p' if planar else 'rgba','-'],capture_output=True,check=True)
  if planar:
   # Compare decoded planes with the renderer's nearest chroma sampling. FFmpeg's
   # RGB converter chooses a different chroma filter for odd-sized textures.
   cw,ch=(w+1)//2,(h+1)//2;size=w*h*2+cw*ch*2
   data=np.frombuffer(reference.stdout,dtype=np.uint8).reshape(-1,size)[indices]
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
  else:
   raw=np.frombuffer(reference.stdout,dtype=np.uint8).reshape(-1,h,w,4);expected=raw[indices].astype(np.int16)
  if (ow,oh)!=(w,h):expected=expected[:,np.arange(oh)*h//oh][:,:,np.arange(ow)*w//ow]
  diff=np.abs(actual-expected);alpha=int(diff[:,:,:,3].max());rgb=int(diff[:,:,:,:3].max());result.update(maxRgbDifference=rgb,maxAlphaDifference=alpha,passed=alpha==0 and rgb<=4,backwardSeekExact=bool(np.array_equal(actual[0],actual[-1])))
  result['passed'] &= result['backwardSeekExact'];return result
 with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:results=list(pool.map(run,enumerate(files)))
 # Header truncation must fail before attempting decoder allocations.
 sample=files[0].read_bytes();malformed=[]
 for length in [0,1,4,8,16,64,128,len(sample)//2]:
  path=out/f'truncated-{length}.webm';path.write_bytes(sample[:length]);r=subprocess.run([str(binary),str(path),str(out/'unused.raw'),'0'],capture_output=True);malformed.append(r.returncode!=0)
 report={'passed':all(r['passed'] for r in results) and all(malformed),'videos':len(results),'portraitVideos':sum('/portrait/' in r['path'] for r in results),'menuVideos':sum('/glue/' in r['path'] for r in results),'framesDecodedByReference':sum(r['frames'] for r in results),'selectedFramesCompared':len(results)*4,'maxRgbDifference':max(r.get('maxRgbDifference',0) for r in results),'maxAlphaDifference':max(r.get('maxAlphaDifference',0) for r in results),'truncatedFilesRejected':sum(malformed),'failures':[r for r in results if not r['passed']],'physicalAndroidTested':False,'codecLibrarySha256':hashlib.sha256(a.vpx_library.read_bytes()).hexdigest(),'limits':['Production software decoder is tested on host with the same pinned libvpx source as Android. YUV frames use nearest chroma sampling and are compared to independently converted FFmpeg planes. Phone performance and Android Canvas presentation remain untested.']}
 report['sourceSha256']={name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest() for name in ['native/remastered/webm.h', 'native/remastered/webm_jni.cpp', 'app/src/main/java/org/openbw/androidtest/Hd2Movie.java', 'vendor/libvpx-1.15.2.tar.gz', 'third_party/libvpx/BUILD.json', 'scripts/build_vpx.py', 'tests/native_hd2_webm.cpp', 'tests/run_hd2_webm.py']}
 if a.report:a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps(report));return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
