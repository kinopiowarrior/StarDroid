#!/usr/bin/env python3
"""Prove unchanged DDS decoder/parser bytes across the reviewed HD portrait-window correction."""
from pathlib import Path
import argparse,hashlib,json,zipfile
from run_hd2_ui_scope133 import MEMORY_METHODS,replace_once
ROOT=Path(__file__).resolve().parents[1];REL='app/src/main/java/org/openbw/androidtest/RemasteredArt.java'
SEALED_SHA='5b69e62d7c7a8b9d857e69f9ca97170ae713744d6116f998311527ed553bcf2e'
def sha(b):return hashlib.sha256(b).hexdigest()
EDITS=[('''    Bitmap portraitRim = texture(directory + "conover.dds", -1);
    if (left == null || center == null || right == null || portraitRim == null
        || portraitRim.getWidth() != PortraitLayout134.RIM_SIZE
        || portraitRim.getHeight() != PortraitLayout134.RIM_SIZE) return;''','''    if (left == null || center == null || right == null) return;'''),
('''    int[] rim = new int[PortraitLayout134.RIM_SIZE * PortraitLayout134.RIM_SIZE];
    portraitRim.getPixels(rim, 0, PortraitLayout134.RIM_SIZE, 0, 0,
        PortraitLayout134.RIM_SIZE, PortraitLayout134.RIM_SIZE);
''',''),
('''    // Keep the Classic world/minimap cutouts and controls. Only the authored HD
    // portrait has different geometry: restore the old hole, then transfer the
    // actual HD rim's color/alpha around its 56x60 logical video viewport.
    int videoLeft = PortraitLayout134.videoLeft(race), videoTop = PortraitLayout134.videoTop();
    for (int y = 0; y < 960; y++) for (int x = 0; x < 1280; x++) {
      int alpha = original[(y / 2) * 640 + x / 2] >>> 24;
      if (x >= 826 && x < 946 && y >= 820 && y < 932)
        alpha = pixels[y * 1280 + x] >>> 24;
      if (x >= videoLeft && x < videoLeft + PortraitLayout134.VIDEO_WIDTH
          && y >= videoTop && y < videoTop + PortraitLayout134.VIDEO_HEIGHT)
        pixels[y * 1280 + x] = rim[(y - PortraitLayout134.RIM_TOP) * PortraitLayout134.RIM_SIZE
            + x - PortraitLayout134.rimLeft(race)];
      else if (alpha == 0) pixels[y * 1280 + x] = 0;''','''    // Reuse the console's exact cutouts: UI hits, drag-selection and dialogue
    // clearance all use this same classic geometry, independent of graphics mode.
    for (int y = 0; y < 960; y++) for (int x = 0; x < 1280; x++) {
      int alpha = original[(y / 2) * 640 + x / 2] >>> 24;
      if (alpha == 0) pixels[y * 1280 + x] = 0;''')]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--baseline-zip',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/hd2-ui-scope134.json');a=p.parse_args()
 assert sha(a.baseline_zip.read_bytes())==SEALED_SHA,'Wrong sealed1.7.1 archive'
 with zipfile.ZipFile(a.baseline_zip)as z:
  sealed=z.read('StarDroid-1.7.1/'+REL);old_scope=z.read('StarDroid-1.7.1/validation/hd2-ui-scope133.json');corpus_bytes=z.read('StarDroid-1.7.1/validation/hd2-ui-assets131.json')
 current=(ROOT/REL).read_text();reconstructed=current
 for now,then in EDITS:reconstructed=replace_once(reconstructed,now,then)
 assert reconstructed.encode()==sealed,'Unreviewed RemasteredArt changes outside three console hunks'
 evidence=json.loads(old_scope);corpus=json.loads(corpus_bytes)
 assert evidence['passed'] and evidence['sourceSha256'][REL]==sha(sealed)
 assert evidence['corpusEvidence']['sha256']==sha(corpus_bytes) and corpus['passed']
 # Replay prior memory/backdrop continuity transforms, instead of trusting a
 # historical passed flag or updating its hashes to match changed code.
 prior=reconstructed
 for now,then in [(MEMORY_METHODS,'  private static final long CACHE_BYTES = 48L << 20;'),
 ('static boolean enabled() { return root != null && cacheLimit > 0; }','static boolean enabled() { return root != null; }'),
 ('if (directory == null || cacheLimit == 0 || path == null) return null;','if (directory == null || path == null) return null;'),
 ('if (!enabled() || cacheLimit == 0) return null;','if (!enabled()) return null;'),
 ('while (!textures.isEmpty() && textureBytes + used > cacheLimit) {','while (!textures.isEmpty() && textureBytes + used > CACHE_BYTES) {'),
 ('if (used <= cacheLimit) { textures.put(key, bitmap); textureBytes += used; }','if (used <= CACHE_BYTES) { textures.put(key, bitmap); textureBytes += used; }'),
 ('Map<Bitmap, String> backdrops = Collections.synchronizedMap(new WeakHashMap<Bitmap, String>())','Map<Bitmap, Bitmap> backdrops = Collections.synchronizedMap(new WeakHashMap<Bitmap, Bitmap>())'),
 ('String path = viewportWidth > 640 ? backdrops.get(classic) : null;\n    Bitmap hd = path == null ? null : texture(path, -1);','Bitmap hd = viewportWidth > 640 ? backdrops.get(classic) : null;'),
 ('backdrops.put(classic.image, path);','backdrops.put(classic.image, hd);')]:prior=replace_once(prior,now,then)
 assert sha(prior.encode())==corpus['sourceSha256'][REL]
 assert corpus['textures']==2497 and corpus['pixelsCompared']==188537324
 texture='  private static synchronized Bitmap texture('
 assert current[current.index(texture):]==reconstructed[reconstructed.index(texture):],'Texture/group/DDS code changed'
 fresh=[]
 for name in ['graphics-memory134.json','portrait-layout134.json']:
  path=ROOT/'validation'/name;report=json.loads(path.read_text());assert report['passed']
  assert all(sha((ROOT/key).read_bytes())==value for key,value in report['sourceSha256'].items()),'Stale behavior report '+name
  fresh.append(path)
 tracked=[ROOT/REL,Path(__file__),ROOT/'tests/run_hd2_ui_scope133.py',*fresh]
 report={'passed':True,'testedBuild':134,'sourceSha256':{str(f.relative_to(ROOT)):sha(f.read_bytes())for f in tracked},
 'sealedBaseline':{'sourceZipSha256':SEALED_SHA,'sourceSha256':sha(sealed),'scopeReceiptSha256':sha(old_scope)},
 'corpusEvidence':{'report':'validation/hd2-ui-assets131.json','sha256':sha(corpus_bytes),'testedSourceSha256':corpus['sourceSha256'][REL],'textures':2497,'pixelsCompared':188537324},
 'verification':'Reversing three fully enumerated reviewed portrait-console substitutions reconstructs every byte of sealed1.7.1 RemasteredArt. Texture loading, group parsing and DDS helper/decoder suffix are directly byte-identical. Replaying previous memory/backdrop substitutions reconstructs the exact original DDS corpus source hash.',
 'changedBehaviorGates':[str(f.relative_to(ROOT))for f in fresh],'physicalAndroidTested':False,
 'limits':['Exact-source continuity plus prior corpus evidence; no new full2497-texture corpus execution is claimed. Current actualDDS cache/Classic transition and authored console-mask composition have separate fresh behavior gates. Android GPU rendering and device performance are unmeasured.']}
 a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':True,'reviewedConsoleSubstitutions':3,'corpusTextures':2497,'changedBehaviorGates':report['changedBehaviorGates']}))
if __name__=='__main__':main()
