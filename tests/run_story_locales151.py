#!/usr/bin/env python3
"""Host checks for language-first story selection and partial installed UI text."""
from pathlib import Path
import argparse,hashlib,json,subprocess,shutil
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/test-deps/json.jar')
 p.add_argument('--output',type=Path,default=ROOT/'build-native/story-locales151')
 a=p.parse_args();out=a.output;package=out/'src/org/openbw/androidtest';package.mkdir(parents=True,exist_ok=True)
 stubs={
  'NativeBridge.java':'package org.openbw.androidtest;class NativeBridge {static byte[] archiveText(String p){return null;}}',
  'NearbyProtocol.java':'package org.openbw.androidtest;class NearbyProtocol {static final int MAX_MAP=64*1024*1024;}',
  'NativeMapArchive.java':'package org.openbw.androidtest;class NativeMapArchive {static void inspect(java.io.File f,long max){throw new AssertionError("Unused map import");}}'}
 for name,text in stubs.items():(package/name).write_text(text)
 names='StoryScript151 LocaleAvailability150 GameLocales149 InstalledLanguageKeys149 GameLanguage NativeScenarioText NativeMapInfo MapExpansion116 PortText StockText143 ClassicLayouts140 NativeData ProjectFiles CampaignData CampaignCatalog'.split()
 sources=[SRC/(name+'.java')for name in names]+[ROOT/'tests/StoryLocales151Test.java']
 subprocess.run(['javac','-encoding','UTF-8','--release','8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,sources),*map(str,package.glob('*.java'))],check=True)
 shutil.rmtree(out/'fixtures',ignore_errors=True)
 run=subprocess.run(['java','-cp',str(out/'classes')+':'+str(a.json_jar),'org.openbw.androidtest.StoryLocales151Test',str(out/'fixtures'),str(ROOT/'app/src/main/assets/native/ui-languages.tsv'),str(ROOT/'app/src/main/assets/native/game-ui-languages143.tsv')],text=True,capture_output=True)
 print(run.stdout+run.stderr);run.check_returncode()
 result=json.loads(next(line[7:]for line in run.stdout.splitlines()if line.startswith('RESULT ')))
 source_hash={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest()for f in sources}
 report={'passed':result['passed'],'build':151,'result':result,'sourceSha256':source_hash,'scope':'Production script parsing, locale capability discovery and language-first SD/HD lookup with synthetic translations in 12 non-English locales, CP1251 decoding, static captions, malformed fallback and partial UI labels. No retail language pack or physical Android was available.'}
 (ROOT/'validation/story-locales151.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
