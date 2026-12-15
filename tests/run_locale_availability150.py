#!/usr/bin/env python3
"""Check actual language capabilities, missing and partial files, and stale catalogues."""
from pathlib import Path
import argparse,hashlib,json,subprocess,shutil
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['generation','classic-core','extractor','campaign-bundle','java-home','json-jar','output']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/locale-availability150.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 table=out/'owned-stat_txt.tbl';subprocess.run([str(a.extractor),str(a.classic_core),'rez/stat_txt.tbl',str(table)],check=True)
 package=out/'src/org/openbw/androidtest';package.mkdir(parents=True,exist_ok=True)
 stubs={
 'NativeBridge.java':'''package org.openbw.androidtest;class NativeBridge {static byte[] defaultTable;static java.util.Map<String,byte[]> tables=new java.util.HashMap<>();static byte[] archiveText(String p){return tables.containsKey(p)?tables.get(p):new java.io.File(p).length()>1048576?defaultTable:null;} }''',
 'NearbyProtocol.java':'''package org.openbw.androidtest;class NearbyProtocol {static final int MAX_MAP=64*1024*1024;}''',
 'NativeMapArchive.java':'''package org.openbw.androidtest;class NativeMapArchive {static void inspect(java.io.File f,long max){throw new AssertionError("Unexercised map-import boundary");}}'''}
 for name,text in stubs.items():(package/name).write_text(text)
 names='LocaleAvailability150 GameLocales149 InstalledLanguageKeys149 GameLanguage NativeScenarioText NativeMapInfo MapExpansion116 PortText StockText143 ClassicLayouts140 NativeData ProjectFiles CampaignData CampaignCatalog'.split()
 sources=[SRC/(name+'.java')for name in names]+[ROOT/'tests/LocaleAvailability150Test.java'];tracked=sources+[Path(__file__),SRC/'NativeSurface.java',SRC/'RemasteredStory.java',SRC/'RemasteredArt.java',SRC/'ClassicMovies140.java',SRC/'NativeCampaign.java',SRC/'NativeBridge.java']
 before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 surface=(SRC/'NativeSurface.java').read_text();begin=surface.index('private void loadArchives(');end=surface.index('GameLanguage.selectDataTable149',begin);init=surface[begin:end]
 assert init.index('GameLocales149.inspectFresh150')<init.index('GameLocales149.configure')<init.index('NativeBridge.setContentLanguages149'),'Renderer startup must verify saved language before configuration and native routing' 
 shutil.rmtree(out/'fixtures',ignore_errors=True)
 subprocess.run([str(a.java_home/'bin/javac'),'-encoding','UTF-8','--release','8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,sources),*map(str,package.glob('*.java'))],check=True)
 run=subprocess.run([str(a.java_home/'bin/java'),'-Xmx768m','-cp',str(out/'classes')+':'+str(a.json_jar),'org.openbw.androidtest.LocaleAvailability150Test',str(out/'fixtures'),str(a.generation),str(table),str(ROOT/'app/src/main/assets/native/ui-languages.tsv'),str(ROOT/'app/src/main/assets/native/game-ui-languages143.tsv'),str(a.campaign_bundle),str(a.classic_core)],text=True,capture_output=True)
 (out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode()
 result=json.loads(next(line[7:]for line in run.stdout.splitlines()if line.startswith('RESULT ')));assert result['passed']
 assert before=={n:sha(ROOT/n)for n in before},'Tested source changed during run'
 report={'passed':True,'testedBuild':150,'result':result,'sourceSha256':before,'inputs':{'classicCore':sha(a.classic_core),'campaignBundle':sha(a.campaign_bundle),'extractedStatTable':sha(table)},'physicalAndroidTested':False,'scope':'Actual Java capability discovery and routing with actual owned English archives and synthetic partial/corrupt capability fixtures across13locales. Native archiveText is bounded to the supplied real extracted original table; MPQ speech metadata parsed by productionJava. No audio decoding or physicalAndroid claim.'}
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
