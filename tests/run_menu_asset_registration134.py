#!/usr/bin/env python3
"""Measure real authored menu-frame registration and the Zerg hover canvas correction."""
from pathlib import Path
import argparse,hashlib,json,subprocess
import numpy as np
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def decode(assets,path,out):
 p=assets/path;meta=json.loads(subprocess.check_output(['ffprobe','-v','quiet','-show_entries','stream=codec_name,width,height','-of','json',str(p)]))['streams'][0]
 target=out/(path.replace('/','_')+'.png');cmd=['ffmpeg','-y','-v','error','-threads','1','-c:v','libvpx' if meta['codec_name']=='vp8' else 'libvpx-vp9','-i',str(p),'-frames:v','1','-threads','1',str(target)]
 subprocess.run(cmd,check=True,capture_output=True);return Image.open(target).convert('RGBA'),meta,target

def registration(background,frame,origin,size):
 bg=np.array(background.convert('RGB')).astype(float);t=np.array(frame.resize(size,Image.Resampling.LANCZOS));h,w=t.shape[:2];y,x=np.mgrid[:h,:w]
 # Opaque side scenery excludes the animated central crystal/hologram.
 y,x=np.where((t[:,:,3]>245)&((x<w*.22)|(x>w*.78)));keep=np.arange(0,len(x),8);x=x[keep];y=y[keep];target=t[y,x,:3].astype(float)
 assert len(x)>500;target-=target.mean(axis=0);rows=[]
 for dy in range(-4,5):
  for dx in range(-4,5):
   xx=origin[0]+dx;yy=origin[1]+dy;valid=(y+yy>=0)&(y+yy<bg.shape[0])&(x+xx>=0)&(x+xx<bg.shape[1]);actual=bg[y[valid]+yy,x[valid]+xx];actual-=actual.mean(axis=0);wanted=target[valid]
   corr=float((actual*wanted).sum()/max(1,float(np.sqrt((actual*actual).sum()*(wanted*wanted).sum()))));rows.append((corr,dx,dy))
 best=max(rows);current=next(v[0]for v in rows if v[1:]==(0,0))
 assert best[0]>.98 and abs(best[1])<=1 and abs(best[2])<=1
 return {'bestSceneryCorrelation':best[0],'bestDeltaHdPixels':[best[1],best[2]],'authoredOriginCorrelation':current,'samples':len(x),'authoredOriginHdPixels':list(origin),'frameSizeHdPixels':list(size)}

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--assets',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/menu-asset-registration134.json');a=p.parse_args();out=a.output.resolve();assert not out.is_relative_to(ROOT);out.mkdir(parents=True,exist_ok=True)
 files=['glue/readyp/glow.webm','glue/readyz/start.webm','glue/readyz/starton.webm','hd2/glue/readyt/start.webm','hd2/glue/readyt/starton.webm'];decoded={};frames={};metadata={}
 for path in files:decoded[path],metadata[path],frames[path]=decode(a.assets,path,out)
 before={path:sha(a.assets/path)for path in files}
 pbg=Image.open(a.assets/'hd2/glue/palrp/backgnd.dds');zbg=Image.open(a.assets/'hd2/glue/palrz/backgnd.dds')
 # Fullscreen1706x960 means the central640logical plane starts at213HDpx.
 registrations={'protossIdle':registration(pbg,decoded[files[0]],(213+(417+27)*2,(237-11)*2),(320,360)),
 'zergIdle':registration(zbg,decoded[files[1]],(213+(416+1)*2,(194-2)*2),(448,576))}
 idle=np.array(decoded[files[1]]);hover=decoded[files[2]];assert idle.shape[:2]==(1152,896) and hover.size==(896,1152),'Changed authored canvases'
 y,x=np.mgrid[:idle.shape[0],:idle.shape[1]];r=idle[:,:,0].astype(float);g=idle[:,:,1].astype(float);b=idle[:,:,2].astype(float)
 mask=(idle[:,:,3]>240)&(b>g*1.3)&(r>g*1.2)&(np.maximum(r,b)>120)&(x>224)&(x<655)&(y>800)&(y<1020)
 old=np.zeros((1152,896),dtype=np.uint8);old[:912,:]=np.array(hover.resize((896,912),Image.Resampling.LANCZOS))[:,:,3];new=np.array(hover)[:,:,3]
 previous=float((old[mask]>10).mean());corrected=float((new[mask]>10).mean());assert mask.sum()>15000 and previous<.02 and corrected>.98
 handoff=ROOT/'validation/menu-handoff134.json';h=json.loads(handoff.read_text());assert h['passed'] and all(sha(ROOT/n)==v for n,v in h['sourceSha256'].items()),'Handoff evidence stale'
 assert before=={path:sha(a.assets/path)for path in files}
 result={'passed':True,'testedBuild':134,'unchangedBackgroundRegistration':registrations,
 'zergHover':{'decodedIdleCanvas':[896,1152],'decodedHoverCanvas':[896,1152],'oldLogicalHeight':228,'correctedLogicalHeight':288,'lowerCrystalPixels':int(mask.sum()),'oldGlowCoverage':previous,'correctedGlowCoverage':corrected,'oldMeanAlpha':float(old[mask].mean()),'correctedMeanAlpha':float(new[mask].mean())},
 'terranAuthoredInputs':{path:metadata[path]for path in files if '/readyt/'in path},'assetSha256':{**before,**{path:sha(a.assets/path)for path in ['hd2/glue/palrp/backgnd.dds','hd2/glue/palrz/backgnd.dds','rez/flc.json']}},
 'frameSha256':{path:sha(frame)for path,frame in frames.items()},'sourceSha256':{str(f.relative_to(ROOT)):sha(f)for f in [Path(__file__),handoff,ROOT/'app/src/main/java/org/openbw/androidtest/RemasteredMenu.java',ROOT/'app/src/main/java/org/openbw/androidtest/NativeArt.java',ROOT/'app/src/main/java/org/openbw/androidtest/NativeGlue.java']},
 'physicalAndroidTested':False,'scope':'Actual imported WebM frames decoded with alpha and compared against actualDDS backdrop pixels. The unchanged Protoss/Zerg idle placements remain registered within one physicalHDpixel. Zerg hover source shares the idle canvas; removing vertical compression restores glow coverage of the lower crystal. Actualproduction mapping/pending behavior is separately bound to menu-handoff134.',
 'limits':['A small manually defined lower-crystal region and explicit color/opacity predicate provide an independent fixture oracle, not a general image-recognition model. Decoder is hostffmpeg/libvpx; Androidpresentation and performance unmeasured. Terran idle is authored197x289 while hover395x580; this patch preserves suppliedassets and cannot create missing higherresolution idleart.']}
 a.report.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({'passed':True,'oldGlowCoverage':previous,'correctedGlowCoverage':corrected,'registrations':registrations}))
if __name__=='__main__':main()
