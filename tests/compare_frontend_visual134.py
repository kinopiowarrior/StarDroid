#!/usr/bin/env python3
"""Seal paired actual-asset frontend captures and unchanged Classic pixels."""
import argparse,hashlib,json
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['baseline-root','baseline','candidate','report']:p.add_argument('--'+n,type=Path,required=True)
 a=p.parse_args();old_path=a.baseline.with_suffix('.json');new_path=a.candidate.with_suffix('.json');old=json.loads(old_path.read_text());new=json.loads(new_path.read_text())
 assert old['passed'] and new['passed']
 for report,root in [(old,a.baseline_root),(new,ROOT)]:
  assert all(sha(root/n)==h for n,h in report['sourceSha256'].items()),'Project source drift'
  assert all(sha(ROOT/n)==h for n,h in report['testSha256'].items()),'Harness source drift'
 assert old['assetSha256']==new['assetSha256'],'Paired inputs differ'
 probe=Image.new('RGBA',(1,1),(0,0,0,255));changed=probe.copy();changed.putpixel((0,0),(1,0,0,255));assert probe.tobytes()!=changed.tobytes(),'RGB-only difference oracle failed'
 captures=[]
 for f in sorted(a.candidate.glob('presentation-classic-*.png')):
  before=a.baseline/f.name;assert before.is_file(),f'Missing Classic baseline {f.name}'
  x,y=Image.open(before).convert('RGBA'),Image.open(f).convert('RGBA');assert x.size==y.size and x.tobytes()==y.tobytes(),f'Classic pixels changed: {f.name}'
  captures.append({'file':f.name,'sha256':sha(f),'pixels':x.width*x.height})
 assert len(captures)==48,'Expected21 Classic frontend and27 Classic HUD captures'
 before_commands=[m for m in old['metrics']if 'commandRace'in m];after_commands=[m for m in new['metrics']if 'commandRace'in m]
 assert before_commands==after_commands and len(after_commands)==486,'Command rendering/hit geometry changed'
 old_spill=[m for m in old['metrics']if m.get('width')==1536 and 'outsideArtPixels'in m];new_spill=[m for m in new['metrics']if m.get('width')==1536 and 'outsideArtPixels'in m]
 assert any(m['outsideArtPixels']>0 for m in old_spill) and all(m['outsideArtPixels']==0 for m in new_spill),'Panel overhang not reproduced/fixed'
 old_dim=[m for m in old['metrics']if 'undimmedSidePixels'in m];new_dim=[m for m in new['metrics']if 'undimmedSidePixels'in m]
 assert all(m['undimmedSidePixels']>0 for m in old_dim) and all(m['undimmedSidePixels']==0 for m in new_dim),'Scenery dimmer not reproduced/fixed'
 portraits=[m for m in new['metrics']if 'hudRace'in m];assert len(portraits)==27 and all(m['portraitW']==56 and m['portraitH']==60 for m in portraits)
 sources=dict(new['sourceSha256']);sources['tests/compare_frontend_visual134.py']=sha(Path(__file__))
 report={'passed':True,'sourceSha256':sources,'baselineSourceSha256':old['sourceSha256'],'assetSha256':new['assetSha256'],'assetsVerifiedBeforeAndAfter':True,'baselineReportSha256':sha(old_path),'candidateReportSha256':sha(new_path),'baselineResult':old['result'],'candidateResult':new['result'],'rgbOnlyDifferenceSelfCheck':True,'classicPixelComparisons':captures,'unchangedCommandHitRecords':len(after_commands),'baselineOverhang':old_spill,'candidateOverhang':new_spill,'baselineDimmer':old_dim,'candidateDimmer':new_dim,'portraitGeometry':portraits,'localizedObjectives':[m for m in new['metrics']if 'objectivesLocale'in m],'renders':new['renders'],'physicalAndroidTested':False,'limits':['Production Java draw methods, actual imported DDS/fonts and FFmpeg-decoded WebM frames execute on an AWT Canvas adapter; this is not an Android device or GPU performance claim.','The adapter implements isolated portrait layers and DST_IN alpha composition. Dimmer pixel comparison excludes the outermost image row to avoid fractional AWT fill-edge rounding; authored outer horizontal clipping is checked separately.','Classic portrait video content is represented by the retained decoder boundary; its viewport, console, commands and hit layout are compared pixel-for-pixel. Actual HD portrait frames and 14 retail heading layouts and all9 supported app translations execute in this gate.']}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':True,'candidateChecks':new['result']['checks'],'classicCaptures':len(captures),'unchangedCommandHitRecords':len(after_commands),'candidateRenders':new['result']['renders']}))
if __name__=='__main__':main()
