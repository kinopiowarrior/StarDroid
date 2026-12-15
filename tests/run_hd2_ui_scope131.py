#!/usr/bin/env python3
"""Bind the completed DDS corpus run across the isolated backdrop-cache change.

This verifies continuity of the tested decoder; it does not claim another corpus run.
"""
from pathlib import Path
import hashlib,json
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'app/src/main/java/org/openbw/androidtest/RemasteredArt.java'
CORPUS=ROOT/'validation/hd2-ui-assets131.json'
def sha(data):return hashlib.sha256(data).hexdigest()
def main():
 current=SOURCE.read_text();prior=current
 changes=[
  ('Map<Bitmap, String> backdrops = Collections.synchronizedMap(new WeakHashMap<Bitmap, String>())',
   'Map<Bitmap, Bitmap> backdrops = Collections.synchronizedMap(new WeakHashMap<Bitmap, Bitmap>())'),
  ('String path = viewportWidth > 640 ? backdrops.get(classic) : null;\n    Bitmap hd = path == null ? null : texture(path, -1);',
   'Bitmap hd = viewportWidth > 640 ? backdrops.get(classic) : null;'),
  ('backdrops.put(classic.image, path);','backdrops.put(classic.image, hd);')]
 for now,then in changes:
  if prior.count(now)!=1:raise RuntimeError('Backdrop change is not the reviewed isolated change')
  prior=prior.replace(now,then,1)
 corpus=json.loads(CORPUS.read_text());expected=corpus['sourceSha256'][str(SOURCE.relative_to(ROOT))]
 passed=sha(prior.encode())==expected and corpus['passed'] and corpus['textures']==2497 and corpus['pixelsCompared']==188537324
 report={'passed':passed,'testedBuild':131,'sourceSha256':{str(p.relative_to(ROOT)):sha(p.read_bytes()) for p in [SOURCE,Path(__file__),CORPUS]},
  'corpusEvidence':{'report':str(CORPUS.relative_to(ROOT)),'sha256':sha(CORPUS.read_bytes()),'testedSourceSha256':expected,'textures':corpus['textures'],'pixelsCompared':corpus['pixelsCompared']},
  'verification':'Reversing only three reviewed backdrop-cache substitutions exactly reconstructs the source used by the completed DDS corpus run. DDS decoding, group parsing, texture loading and all other source bytes are unchanged.',
  'changedBehaviorGate':'validation/frontend-widescreen131.json',
  'physicalAndroidTested':False,'limits':['Continuity proof plus the existing corpus evidence; the DDS corpus was not rerun after the path-backed backdrop lookup. Actual backdrop cache eviction and redraw are exercised by frontend-widescreen131.']}
 target=ROOT/'validation/hd2-ui-scope131.json';target.write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps({'passed':passed,'report':str(target),'corpusReportSha256':sha(CORPUS.read_bytes())}))
 if not passed:raise RuntimeError('Decoder continuity proof failed')
if __name__=='__main__':main()
