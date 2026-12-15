#!/usr/bin/env python3
"""Verify DDS decoder continuity from sealed1.7.0 and execute cache-policy evidence.

This is an exact source-continuity proof, not another full DDS corpus execution.
The changed cache admission/release behavior has an independent current Java run.
"""
from pathlib import Path
import argparse, hashlib, json, zipfile
ROOT=Path(__file__).resolve().parents[1]
REL='app/src/main/java/org/openbw/androidtest/RemasteredArt.java'
SEALED_SHA='d77ab8ec3e1b5893f4b3a06b95dd2247cea7ed09abf8f8ce731c4fd108d77a34'
def sha(data):return hashlib.sha256(data).hexdigest()
def replace_once(text,now,then):
 if text.count(now)!=1:raise AssertionError('Reviewed edit is absent or ambiguous: '+now[:100])
 return text.replace(now,then,1)
MEMORY_METHODS='''  private static volatile long cacheLimit = 48L << 20;

  static synchronized void setMemoryLimit(long bytes) {
    cacheLimit = Math.max(0, bytes);
    while (!textures.isEmpty() && textureBytes > cacheLimit) {
      Map.Entry<String, Bitmap> first = textures.entrySet().iterator().next();
      textureBytes -= first.getValue().getAllocationByteCount();
      textures.remove(first.getKey());
    }
    if (cacheLimit == 0) clearMemory();
  }

  static synchronized void trimMemory() {
    // Active screens own their replacements through weak classic-image keys.
    // Drop reusable cache ownership without making those screens flash to SD.
    textures.clear(); groups.clear(); missing.clear(); textureBytes = 0;
  }

  static synchronized void clearMemory() {
    textures.clear(); groups.clear(); groupSources.clear(); missing.clear();
    replacements.clear(); backdrops.clear(); wireStates.clear(); textureBytes = 0;
  }'''
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--baseline-zip',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/hd2-ui-scope133.json');a=p.parse_args()
 archive=a.baseline_zip.read_bytes();assert sha(archive)==SEALED_SHA,'Wrong sealed1.7.0 source ZIP'
 prefix='StarDroid-1.7.0/'
 with zipfile.ZipFile(a.baseline_zip)as z:
  sealed=z.read(prefix+REL);old_scope_bytes=z.read(prefix+'validation/hd2-ui-scope131.json');old_corpus_bytes=z.read(prefix+'validation/hd2-ui-assets131.json')
 current=(ROOT/REL).read_text();reconstructed=current
 # Complete reviewed delta: cache limit/mutators, zero-budget admission guards,
 # and the two existing LRU comparisons. No decoder/parser/layout edits allowed.
 edits=[(MEMORY_METHODS,'  private static final long CACHE_BYTES = 48L << 20;'),
 ('static boolean enabled() { return root != null && cacheLimit > 0; }','static boolean enabled() { return root != null; }'),
 ('if (directory == null || cacheLimit == 0 || path == null) return null;','if (directory == null || path == null) return null;'),
 ('if (!enabled() || cacheLimit == 0) return null;','if (!enabled()) return null;'),
 ('while (!textures.isEmpty() && textureBytes + used > cacheLimit) {','while (!textures.isEmpty() && textureBytes + used > CACHE_BYTES) {'),
 ('if (used <= cacheLimit) { textures.put(key, bitmap); textureBytes += used; }','if (used <= CACHE_BYTES) { textures.put(key, bitmap); textureBytes += used; }')]
 for now,then in edits:reconstructed=replace_once(reconstructed,now,then)
 assert reconstructed.encode()==sealed,'Unreviewed RemasteredArt changes beyond memory policy'
 old_scope=json.loads(old_scope_bytes);corpus=json.loads(old_corpus_bytes)
 assert old_scope['passed'] and old_scope['sourceSha256'][REL]==sha(sealed)
 assert old_scope['corpusEvidence']['sha256']==sha(old_corpus_bytes)
 assert (ROOT/'validation/hd2-ui-assets131.json').read_bytes()==old_corpus_bytes,'Inherited corpus receipt changed'
 # Independently replay the older three-edit continuity proof against its
 # recorded corpus source hash, rather than trusting its passed flag alone.
 corpus_source=sealed.decode()
 for now,then in [
  ('Map<Bitmap, String> backdrops = Collections.synchronizedMap(new WeakHashMap<Bitmap, String>())','Map<Bitmap, Bitmap> backdrops = Collections.synchronizedMap(new WeakHashMap<Bitmap, Bitmap>())'),
  ('String path = viewportWidth > 640 ? backdrops.get(classic) : null;\n    Bitmap hd = path == null ? null : texture(path, -1);','Bitmap hd = viewportWidth > 640 ? backdrops.get(classic) : null;'),
  ('backdrops.put(classic.image, path);','backdrops.put(classic.image, hd);')]:corpus_source=replace_once(corpus_source,now,then)
 assert sha(corpus_source.encode())==corpus['sourceSha256'][REL]
 assert corpus['passed'] and corpus['textures']==2497 and corpus['pixelsCompared']==188537324
 # Decoder helpers and DDS decode implementation are also directly byte-equal.
 tail='  static int u16(byte[] b, int p)'
 assert current[current.index(tail):]==reconstructed[reconstructed.index(tail):]
 memory_path=ROOT/'validation/graphics-memory133.json';memory=json.loads(memory_path.read_text())
 assert memory['passed'] and memory['testedBuild']==133 and memory['checks']>=198
 assert all(sha((ROOT/name).read_bytes())==expected for name,expected in memory['sourceSha256'].items()),'Memory/cache behavior run is stale'
 tracked=[ROOT/REL,Path(__file__),ROOT/'validation/hd2-ui-assets131.json',memory_path]
 report={'passed':True,'testedBuild':133,'sourceSha256':{str(f.relative_to(ROOT)):sha(f.read_bytes())for f in tracked},
  'sealedBaseline':{'sourceZipSha256':SEALED_SHA,'remasteredArtSha256':sha(sealed),'scopeReceiptSha256':sha(old_scope_bytes)},
  'corpusEvidence':{'report':'validation/hd2-ui-assets131.json','sha256':sha(old_corpus_bytes),'testedSourceSha256':corpus['sourceSha256'][REL],'textures':2497,'pixelsCompared':188537324},
  'verification':'Reversing exactly six reviewed memory-policy substitutions reconstructs every byte of RemasteredArt in the sealed1.7.0 ZIP. Reversing the three prior backdrop-cache substitutions then exactly reconstructs the DDS corpus source hash. DDS decode helper bytes are additionally compared directly.',
  'changedBehaviorGate':{'report':'validation/graphics-memory133.json','sha256':sha(memory_path.read_bytes()),'checks':memory['checks'],'scope':'Current production DDS cache admission, LRU96MiB ceiling, active-screen trim retention, Classic zero admission and HD reload, plus movie/portrait memory policy.'},
  'physicalAndroidTested':False,'limits':['This is reviewed exact-source continuity plus the prior2497-texture corpus receipt; the full DDS corpus was not rerun for133. Current memory-policy behavior was independently executed with synthetic valid DDS fixtures. This proves unchanged decoder/parser bytes, not Android GPU output or device performance.']}
 a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':True,'reviewedMemorySubstitutions':len(edits),'inheritedCorpusTextures':2497,'currentMemoryChecks':memory['checks']}))
if __name__=='__main__':main()
