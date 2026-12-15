#!/usr/bin/env python3
"""Verify all campaign films from owned CASC data without redistributing their contents."""
from pathlib import Path
import argparse, concurrent.futures, hashlib, json, re, subprocess
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def run(cmd, **kw): return subprocess.run(list(map(str,cmd)), check=True, capture_output=True, **kw)
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['assets','imported','vpx-include','vpx-library','java-home','json-jar','output']: p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/cinematic-assets144.json');a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
 names=['starintr','starxintr']+re.findall(r'new Entry\(\d+, "([^"]+)"',(ROOT/'app/src/main/java/org/openbw/androidtest/CinematicCatalog.java').read_text())
 assert len(names)==17 and len(set(names))==17
 binary=a.output/'webm-test'
 run(['g++','-std=c++17','-O2','-pthread','-I'+str(a.vpx_include),ROOT/'tests/native_hd2_webm.cpp',a.vpx_library,'-o',binary])
 def check(name):
  item={'name':name}; source=a.assets/'sd/smk'/f'{name}.webm'; hd=a.assets/'hd2/smk'/f'{name}.webm'
  for kind,reference,destination in [('sd',source,a.imported/'classic-webm/smk'/source.name),('hd',hd,a.imported/'hd2/smk'/hd.name)]:
   expected=sha(reference);assert sha(destination)==expected,(name,kind,'imported bytes differ')
   item[kind+'Sha256']=expected;item[kind+'Bytes']=reference.stat().st_size
  probe=json.loads(run(['ffprobe','-v','error','-select_streams','v:0','-show_entries','frame=best_effort_timestamp_time:stream=width,height,pix_fmt:format=duration','-of','json',source],text=True).stdout)
  frames=probe['frames'];indices=[0,len(frames)//2,len(frames)-1];times=[round(float(frames[i]['best_effort_timestamp_time'])*1000) for i in indices]
  native=a.output/(name+'-native.rgba'); n=run([binary,source,native,*times,times[0]],text=True);w,h,duration,interval=map(int,n.stdout.split());assert (w,h)==(320,308)
  reference=a.output/(name+'-reference.rgba')
  expression='+'.join('eq(n\\,%d)'%i for i in indices)
  # Decode the entire SD clip and its audio track; only retain three reference pictures.
  run(['ffmpeg','-v','error','-threads','1','-c:v','libvpx-vp9','-i',source,'-map','0:v:0','-vf','select='+expression,'-vsync','0','-pix_fmt','rgba','-f','rawvideo',reference,'-map','0:a:0','-f','null','-','-y'])
  actual=np.frombuffer(native.read_bytes(),dtype='<u4').reshape(4,h,w)
  actual=np.stack([(actual>>16)&255,(actual>>8)&255,actual&255,actual>>24],axis=3).astype(np.int16)
  expected=np.frombuffer(reference.read_bytes(),dtype=np.uint8).reshape(3,h,w,4).astype(np.int16)
  error=int(np.abs(actual[:3]-expected).max());assert error<=4,(name,error)
  assert np.array_equal(actual[0],actual[3]),(name,'backward seek changed picture')
  native.unlink();reference.unlink()
  hdinfo=json.loads(run(['ffprobe','-v','error','-show_entries','stream=codec_name,width,height:format=duration','-of','json',hd],text=True).stdout)
  sdinfo=json.loads(run(['ffprobe','-v','error','-show_entries','stream=codec_name:format=duration','-of','json',source],text=True).stdout)
  assert {s['codec_name'] for s in sdinfo['streams']}=={'vp9','vorbis'}
  assert {s['codec_name'] for s in hdinfo['streams']}=={'vp9','vorbis'}
  hdout=a.output/(name+'-hd.rgba');hr=run([binary,hd,hdout,1000],text=True);hw,hh,hdms,_=map(int,hr.stdout.split());assert (hw,hh)==(960,540);assert len(hdout.read_bytes())==hw*hh*4;hdout.unlink()
  compatible=abs(hdms-duration)<=max(1000,duration*.03)
  item.update(width=w,height=h,durationMs=duration,intervalMs=interval,hdDurationMs=hdms,matchingCut=compatible,maxPixelDifference=error,decodedSDFrames=len(frames),sampleFrames=5,passed=True)
  return item
 with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool: results=list(pool.map(check,names))
 # Parse the same SD headers with production's bounded Java metadata reader.
 src=a.output/'java/org/openbw/androidtest';src.mkdir(parents=True,exist_ok=True)
 for name in ['ClassicMovies140.java','CinematicCatalog.java']: (src/name).write_text((ROOT/'app/src/main/java/org/openbw/androidtest'/name).read_text())
 (src/'Hd2Movie.java').write_text('package org.openbw.androidtest;class Hd2Movie{static void closeClassicResources140(){}}')
 (src/'Metadata144.java').write_text('package org.openbw.androidtest;import java.io.*;class Metadata144{public static void main(String[]a){if(ClassicMovies140.installedCinematics(new File(a[0])).size()!=17)throw new AssertionError("Installed cinematic count"); for(String p:java.util.Arrays.copyOfRange(a,1,a.length)){ClassicMovies140.Info i=ClassicMovies140.info(new File(p));System.out.println(new File(p).getName()+" "+i.width+" "+i.height+" "+i.duration);}}}')
 classes=a.output/'classes';classes.mkdir(exist_ok=True)
 run([a.java_home/'bin/javac','--release','8','-classpath',a.json_jar,'-d',classes,*src.glob('*.java')])
 parsed=run([a.java_home/'bin/java','-cp',str(classes)+':'+str(a.json_jar),'org.openbw.androidtest.Metadata144',a.imported,*[a.assets/'sd/smk'/f'{name}.webm' for name in names]],text=True)
 for row,result in zip(parsed.stdout.splitlines(),results):
  name,w,h,ms=row.split();assert (int(w),int(h))==(result['width'],result['height']);assert abs(int(ms)-result['durationMs'])<=1
 tracked=['app/src/main/java/org/openbw/androidtest/'+n for n in ['ClassicMovies140.java','Hd2Movie.java','NativeArt.java','CinematicAudio144.java','NativeSurface.java','CinematicCatalog.java']]+['native/remastered/webm.h','native/remastered/webm_jni.cpp','tests/native_hd2_webm.cpp','tests/run_cinematic_assets144.py']
 result={'passed':True,'testedBuild':144,'films':17,'importedAssetsMatchingIndependentExtraction':34,'sampleFrames':sum(r['sampleFrames'] for r in results),'decodedSDFrames':sum(r['decodedSDFrames'] for r in results),'maxPixelDifference':max(r['maxPixelDifference'] for r in results),'physicalAndroidTested':False,'codecLibrarySha256':sha(a.vpx_library),'sourceSha256':{n:sha(ROOT/n) for n in tracked},'results':results,'scope':'All17 actual SD campaign/intro WebMs decoded end-to-end by FFmpeg with Vorbis audio, compared at first/middle/last/backward frames to production decoder using pinned libvpx. All17 HD films checked through production decoder at1s and metadata; all34 imported files byte-identical to independent owned-CASC extraction. Production Java metadata reads all17 SD headers. Android audio output and device playback/performance not exercised.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:v for k,v in result.items() if k not in ['sourceSha256','results','scope']}))
if __name__=='__main__': main()
