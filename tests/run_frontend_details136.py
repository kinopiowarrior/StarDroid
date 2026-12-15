#!/usr/bin/env python3
"""Compare production caption geometry and thumbnail pixels against delivered 1.7.3."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,subprocess,sys

ROOT=Path(__file__).resolve().parents[1]
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['baseline','classic-data','generation','java-home','json-jar','extractor','reuse-assets','output']:
  p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/frontend-details136.json')
 p.add_argument('--reuse-captures',action='store_true',help='Compare an existing completed run only when all executed production inputs still match')
 p.add_argument('--reuse-baseline',action='store_true',help='Retain the unchanged baseline captures and rerender the current candidate')
 a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 assert not out.is_relative_to(ROOT),'Private game assets/captures stay outside source'
 spec=importlib.util.spec_from_file_location('surface_extract',ROOT/'tests/run_lobby_ui94.py');extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
 template=ROOT/'tests/FrontendDetails136Harness.java.in'
 checked=[ROOT/'app/src/main/java/org/openbw/androidtest'/n for n in ['NativeArt.java','NativeGlue.java','MapDetailsLayout.java']]+[template,Path(__file__)]
 before={str(f.relative_to(ROOT)):sha(f)for f in checked}
 for kind,source in [('baseline',a.baseline.resolve()),('candidate',ROOT)]:
  dest=out/kind;dest.mkdir(exist_ok=True)
  for name in ['classic','movies','timed']:
   link=dest/name
   if not link.exists():link.symlink_to((a.reuse_assets/name).resolve(),target_is_directory=True)
  java=source/'app/src/main/java/org/openbw/androidtest'
  harness=dest/'FrontendDetails136.java.in'
  expected=template.read_text().replace('/* DRAW_MAP_THUMBNAIL136 */',extract.method((java/'NativeSurface.java').read_text(),'drawMapThumbnail')).replace('/* MAP_DETAILS_LAYOUT136 */',(java/'MapDetailsLayout.java').read_text().replace('package org.openbw.androidtest;',''))
  if a.reuse_captures or kind=='baseline' and a.reuse_baseline:
   assert harness.read_text()==expected,'Captured method/template changed: '+kind
   retained=json.loads((out/(kind+'.json')).read_text())
   assert retained['passed'] and retained['assetsVerifiedBeforeAndAfter'],'Retained capture run did not pass'
   for n,h in retained['sourceSha256'].items():
    if n.startswith('app/'):
     assert sha(source/n)==h,'Retained capture production input changed: '+n
   continue
  harness.write_text(expected)
  command=[sys.executable,str(ROOT/'tests/run_frontend_visual135.py'),'--source-root',str(source),'--harness',str(harness),'--tested-build','136','--classic-data',str(a.classic_data),'--generation',str(a.generation),'--java-home',str(a.java_home),'--json-jar',str(a.json_jar),'--extractor',str(a.extractor),'--output',str(dest),'--reuse-assets','--report',str(out/(kind+'.json'))]
  with (out/(kind+'.log')).open('w')as log: subprocess.run(command,stdout=log,stderr=subprocess.STDOUT,check=True)
 from PIL import Image
 import numpy as np
 unchanged=translated=thumbnails=0;checks=[]
 for old in sorted((out/'baseline').glob('*.png')):
  name=old.name;new=out/'candidate'/name;b=np.array(Image.open(old));c=np.array(Image.open(new));same=np.array_equal(b,c)
  if name.startswith('classic-') or '-font-'in name and name.endswith('-2.png'):
   assert same,'Unrequested Classic/body text changed: '+name;unchanged+=1
  elif '-font-'in name:
   assert np.array_equal(b[:-2],c[2:]) and not c[:2].any(),'Green action baseline must move exactly one logical pixel: '+name;translated+=1
  elif '-label-'in name and 'gluexpcmpgn-'not in name:
   assert np.array_equal(b[:-2],c[2:]) and not c[:2].any(),'Menu caption moved other than requested baseline: '+name;translated+=1
  elif '-thumbnail-'in name:
   # Smooth thumbnails must not depend on the player's pixelated Classic preference.
   mate=out/'candidate'/name.replace('-pixels-','-smooth-')
   assert np.array_equal(c,np.array(Image.open(mate))),'HD thumbnail sampling follows Classic setting'
   if '-pixels-'in name:
    assert not same,'HD thumbnail still has nearest-neighbor blocks'
    region=c[45:255,45:355,:3].reshape(-1,3)
    assert len(np.unique(region,axis=0))>20,'Bilinear edge colors missing'
   thumbnails+=1
  elif '-label-gluexpcmpgn-'in name:
   id=int(name.split('-')[-2]);step=10 if id in [6,8] else 2
   if id!=6:assert np.array_equal(b[:-step],c[step:]),'Wrong campaign label shift '+name
   else:
    by,bx=np.where(b[:,:,3]>0);cy,cx=np.where(c[:,:,3]>0)
    assert abs((cx.min()+cx.max())/2-628)<2,'Protoss not centered on authored pedestal'
    assert cy.min()-by.min()==10,'Protoss baseline not lowered five logical pixels'
   checks.append(name)
  else:continue
 candidate=json.loads((out/'candidate.json').read_text());baseline=json.loads((out/'baseline.json').read_text())
 current={str(f.relative_to(ROOT)):sha(f)for f in checked};assert current==before,'Production changed during focused run'
 used={'NativeArt','NativeGlue','RemasteredArt','RemasteredMenu','RemasteredFont','PortText','GameLanguage','ClassicFontCipher','MenuLabels','NativeScenarioText'}
 executed={n:h for n,h in candidate['sourceSha256'].items() if Path(n).stem in used or n.startswith('tests/') or n.endswith('ui-languages.tsv')}
 assert all(sha(ROOT/n)==h for n,h in executed.items()),'An executed production dependency changed; rerun captures'
 method=extract.method((ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java').read_text(),'drawMapThumbnail')
 result={'passed':True,'testedBuild':136,'checks':candidate['result']['checks'],'captures':candidate['result']['renders'],'unchangedClassicAndBodyCaptures':unchanged,'exactBaselineTranslations':translated,'thumbnailCases':thumbnails,'campaignLabelCases':len(checks),'sourceSha256':{**executed,**before},'extractedMethodSha256':{'app/src/main/java/org/openbw/androidtest/NativeSurface.java#drawMapThumbnail':hashlib.sha256(method.encode()).hexdigest()},'baselineSourceSha256':{n:h for n,h in baseline['sourceSha256'].items()if Path(n).stem in used},'assetSha256':candidate['assetSha256'],'physicalAndroidTested':False,'scope':'Production NativeArt fonts, NativeGlue captions and extracted NativeSurface thumbnail method draw caller-owned art through an AWT Canvas adapter. Compare every Classic capture, neutral body font, green action shift, campaign pedestal center and bilinear thumbnail output. Only the executed Surface method is bound; unrelated lifecycle/options methods are outside this gate.','limits':['Host raster adapter; physical Android typography and display filtering need device confirmation. Thumbnail input is a deterministic terrain-color pattern; map data generation is unchanged.','Actual movie frame decoding is inherited from the supplied already-validated asset directory; this test does not claim new movie scheduling validation.']}
 a.report.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:v for k,v in result.items()if k not in ['sourceSha256','baselineSourceSha256','assetSha256']},indent=2))
if __name__=='__main__':main()
