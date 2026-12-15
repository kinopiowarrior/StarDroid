#!/usr/bin/env python3
"""Compare source-bound real-asset menu sequences, command geometry and group rows."""
import argparse, hashlib, json
from pathlib import Path
import numpy as np
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def rgba(p): return Image.open(p).convert('RGBA')
def sequence(report,race,step):return next(m for m in report['metrics'] if m.get('sequence')=='glurdy'+race and m.get('step')==step)
def selected(draws,suffix):return next((v for v in draws if v.split('|')[0].endswith(suffix)),None)
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['baseline-root','baseline','candidate','report']:p.add_argument('--'+n,type=Path,required=True)
 a=p.parse_args();op=a.baseline.with_suffix('.json');npth=a.candidate.with_suffix('.json');old=json.loads(op.read_text());new=json.loads(npth.read_text())
 assert old['passed'] and new['passed']
 for report,root in [(old,a.baseline_root),(new,ROOT)]:
  assert all(sha(root/n)==h for n,h in report['sourceSha256'].items()),'Project source drift'
  assert all(sha(ROOT/n)==h for n,h in report['testSha256'].items()),'Harness source drift'
 assert old['assetSha256']==new['assetSha256'],'Paired real inputs differ'
 probe=Image.new('RGBA',(1,1),(0,0,0,255));changed=probe.copy();changed.putpixel((0,0),(1,0,0,255));assert probe.tobytes()!=changed.tobytes()
 classic=[]
 for f in sorted(a.candidate.glob('classic-*.png')):
  if '-large-n8' in f.name or '-large-n12' in f.name:continue
  before=a.baseline/f.name;x,y=rgba(before),rgba(f);assert x.size==y.size and x.tobytes()==y.tobytes(),'Unintended Classic pixels changed: '+f.name
  classic.append({'file':f.name,'sha256':sha(f),'pixels':x.width*x.height})
 assert len(classic)==90,len(classic)
 oc=[m for m in old['metrics']if 'commandRace' in m];nc=[m for m in new['metrics']if 'commandRace' in m]
 assert len(oc)==len(nc)==486
 for x,y in zip(oc,nc):
  assert {k:v for k,v in x.items()if k!='rect'}=={k:v for k,v in y.items()if k!='rect'}
  dx,dy=([(8,-2),(-6,-1),(0,0)][y['commandRace']] if y['hd'] else (0,0));scale=y['scale']
  for i,(u,v) in enumerate(zip(x['rect'],y['rect'])):assert abs(v-u-(dx if i%2==0 else dy)*scale)<.02,(x,y)
 og=[m for m in old['metrics']if 'groupRace' in m];ng=[m for m in new['metrics']if 'groupRace' in m]
 assert len(og)==len(ng)==1296
 for x,y in zip(og,ng):
  assert {k:v for k,v in x.items()if k not in ['rects','oneRow']}=={k:v for k,v in y.items()if k not in ['rects','oneRow']}
  if not y['large'] or y['count']==1:assert x==y,'Compact or single selection geometry changed'
  else:assert y['oneRow'],'Large group still wraps'
 assert any(m['large'] and m['count']==8 and not m['oneRow'] for m in og),'Reported6+2 baseline was not reproduced'
 maps=[m for m in new['metrics']if 'mapEditedRace' in m];assert len(maps)==6 and all(m['delta']==[3,2] for m in maps)
 labels_old=[m for m in old['metrics']if 'labelScreen' in m];labels_new=[m for m in new['metrics']if 'labelScreen' in m]
 assert len(labels_old)==len(labels_new)==18
 for i,(x,y) in enumerate(zip(labels_old,labels_new)):
  # Retail nominal16x and14 use19px and16px line heights respectively.
  if i<6:assert x['buttonHeight']==19 and y['buttonHeight']==16,'HD main caption did not select the nominal14 face'
  else:assert y['buttonHeight']==x['buttonHeight'],'Other caption font size changed'
 label_bounds=[]
 for race,name in [(1,'z'),(2,'t'),(3,'p')]:
  f=a.candidate/('hd-label-start-'+str(race)+'.png');box=rgba(f).getchannel('A').getbbox();assert box
  # These centers come from the actual rendered idle/glow movie rectangle.
  if name in 'zp':
   trace=sequence(new,name,0)['draws'];entry=selected(trace,'start.webm' if name=='z' else 'glow.webm');r=list(map(float,entry.split('|')[3].split(',')));center=r[0]+r[2]/2
   assert abs((box[0]+box[2])/2-center)<=2.5,(name,box,center)
  else:center=543.5
  label_bounds.append({'race':name,'alphaBounds':box,'authoredCenter':center})
 steam=[];temporal=[]
 for race in 'zp':
  frames=[]
  for step in range(16):
   x=sequence(old,race,step);y=sequence(new,race,step);assert x['phase']==y['phase'];phase=y['phase'];f=a.candidate/f'sequence-glurdy{race}-{step:02d}-{phase}.png';frames.append(sha(f))
   if race=='z' and phase=='hover':
    old_paths=[d.split('|')[0]for d in x['draws']];new_paths=[d.split('|')[0]for d in y['draws']]
    assert old_paths.index('glue/readyz/starton.webm')<old_paths.index('glue/readyz/start.webm')
    assert new_paths.index('glue/readyz/start.webm')<new_paths.index('glue/readyz/starton.webm'),'Steam layer remains hidden by idle'
    entry=selected(y['draws'],'starton.webm');parts=entry.split('|');idx=int(parts[1]);assert idx>=0;r=list(map(float,parts[3].split(',')))
    src=np.asarray(rgba(a.candidate/'timed/glue/readyz/starton.webm'/f'{idx+1:03d}.png'))
    yy,xx=np.where((src[:,:,1]>100)&(src[:,:,3]>35)&(np.indices(src.shape[:2])[0]<650))
    assert len(xx)>500,'Steam coverage is empty'
    scale=709/480;offset=(1536-640*scale)/2
    px=np.floor(offset+(r[0]+(xx+.5)*r[2]/src.shape[1])*scale).astype(int);py=np.floor((r[1]+(yy+.5)*r[3]/src.shape[0])*scale).astype(int)
    before=np.asarray(rgba(a.baseline/f.name));after=np.asarray(rgba(f));gain=float((after[py,px,1].astype(float)-before[py,px,1]).mean());assert gain>20,('Steam not visibly restored',step,gain)
    steam.append({'step':step,'sampledSmokePixels':len(xx),'meanGreenGain':round(gain,3),'frameIndex':idx})
  assert len(set(frames))>=12,'Temporal captures did not advance real movie frames'
  temporal.append({'race':race,'states':16,'uniqueCaptureHashes':len(set(frames))})
 sources=dict(new['sourceSha256']);sources['tests/compare_frontend_visual135.py']=sha(Path(__file__))
 report={'passed':True,'sourceSha256':sources,'baselineSourceSha256':old['sourceSha256'],'assetSha256':new['assetSha256'],'assetsVerifiedBeforeAndAfter':True,'baselineReportSha256':sha(op),'candidateReportSha256':sha(npth),'baselineResult':old['result'],'candidateResult':new['result'],'rgbOnlyDifferenceSelfCheck':True,'classicPixelComparisons':classic,'commandHitRecords':len(nc),'commandOffsetsSourcePixels':{'zerg':[16,-4],'terran':[-12,-2],'protoss':[0,0]},'groupLayoutCount':len(ng),'compactAndSingleGeometryUnchanged':True,'allLargeGroupsInOneRow':True,'mapEditWitnesses':maps,'mainMenuFont':{'nominalBefore':'16x','nominalAfter':'14','rasterHeightBefore':19,'rasterHeightAfter':16},'menuFontMetrics':labels_new,'startLabelBounds':label_bounds,'temporalSequences':temporal,'visibleSteamSamples':steam,'renders':new['renders'],'physicalAndroidTested':False,'limits':['Production Java menu/HUD draw methods and actual imported DDS/fonts/GRP execute with an AWT Canvas adapter. Actual VP8 alpha movie frames are sampled at250ms intervals by FFmpeg; Android codec scheduling and device performance are separate gates.','Damage colors are deterministic native-boundary fixtures over actual GRP geometry; real production RemasteredArt.wire maps matching DDS masks. No simulation or damage algorithm change is claimed.','Classic comparison excludes intended large-group row changes for8/12 units; single-unit/compact groups, all menu labels and commands remain byte-identical.','Source registration is independently checked by the menu and HUD asset gates; this capture gate verifies actual production layer order, positive visible steam, bounds, target alignment and unchanged Classic output.']}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':True,'candidateChecks':new['result']['checks'],'renders':new['result']['renders'],'classicComparisons':len(classic),'groupLayouts':len(ng),'commandHitRecords':len(nc),'visibleSteamStates':len(steam)}))
if __name__=='__main__':main()
