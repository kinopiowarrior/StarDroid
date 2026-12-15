#!/usr/bin/env python3
"""Exercise real ZIP/MPQ import, durable catalog, actual completion callback and retained large packs."""
from pathlib import Path
import argparse,hashlib,json,struct,subprocess,time,zipfile
from create_ums_fixtures89 import chunk,strings,unit,mpq
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def scenario(number,bw=True,unknown=False):
 sections={'VER ':struct.pack('<H',0 if unknown else 205 if bw else 63),'DIM ':struct.pack('<HH',32,32),'ERA ':b'\0\0','OWNR':bytes([6,6]+[0]*9+[7]),'SIDE':bytes([1]*11+[7]),'STR ':strings(['Imported map '+str(number),'CC0 import regression']),'SPRP':struct.pack('<HH',1,2),'UNIT':unit(214,0,128,128,1)+unit(214,1,768,768,2),'MTXM':struct.pack('<H',41)*1024,'TRIG':b'','TST ':struct.pack('<I',number)}
 if bw:sections['TYPE']=b'RAWB'
 return b''.join(chunk(k,v)for k,v in sections.items())
def main():
 p=argparse.ArgumentParser();p.add_argument('--baseline-archive',type=Path,required=True);p.add_argument('--java-home',type=Path,default=ROOT/'.tools/jdk-17.0.21+9');p.add_argument('--output',type=Path,default=ROOT/'build-native/map-import162');a=p.parse_args();out=a.output.resolve()/str(time.time_ns());out.mkdir(parents=True,exist_ok=True);fixtures=out/'fixtures';fixtures.mkdir(exist_ok=True)
 assert sha(a.baseline_archive)=='2270e524a6538cf100e74ee63e8cd13f76297e9bb4f54d281b6eabd65502d401'
 def pack(name,entries):
  with zipfile.ZipFile(fixtures/name,'w',zipfile.ZIP_DEFLATED)as z:
   for entry,data in entries:z.writestr(entry,data)
 pack('bw32.zip',[(f'Group {i}/Repeated name.scx',mpq(scenario(i)))for i in range(31)]+[('broken/Rejected map.scx',mpq(b'bad'))])
 pack('mixed64.zip',[(f'Mixed/{i}/Map.scx',mpq(scenario(100+i,i%2==1)))for i in range(64)])
 pack('classic32.zip',[(f'Classic/{i}.scm',mpq(scenario(200+i,False)))for i in range(32)])
 pack('unknown.zip',[('Unknown.scm',mpq(scenario(999,False,True)))]);pack('invalid.zip',[('Broken.scx',mpq(b'bad'))])
 names=['ArchiveImports','NativeArchive','ZipImportBounds','NativeMaps','MapImportTask','MapImportState','MapImportView162','NativeMapCatalog113','MapExpansion116','NativeMapInfo','NativeMapCheck','GameDataOperation','NativeScenarioText','GameLanguage','PortText','NativeReplays','NativeReplayImport']
 tracked=[SRC/(n+'.java')for n in names]+[SRC/'NativeSurface.java',Path(__file__),ROOT/'tests/MapImport162Test.java.in',ROOT/'tests/create_ums_fixtures89.py',ROOT/'tests/run_lobby_ui94.py',ROOT/'tests/extract_interface46.cpp',ROOT/'tests/MapFiles92Test.java',ROOT/'tests/MapImport92Test.java',ROOT/'tests/ArchiveImportConsumers128Test.java',ROOT/'tests/MapCatalog114Test.java']
 before={str(p.relative_to(ROOT)):sha(p)for p in tracked};steps=[]
 def run(name,args,timeout=300):
  start=time.monotonic();log=out/(name+'.log')
  with log.open('w')as f:code=subprocess.run(list(map(str,args)),cwd=ROOT,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
  text=log.read_text(errors='replace');results=[json.loads(line.split('RESULT ',1)[1])for line in text.splitlines()if 'RESULT {'in line]
  steps.append(dict(name=name,exitCode=code,seconds=round(time.monotonic()-start,3),log=str(log),logSha256=sha(log),results=results));print(name,code,flush=True)
  if code:print(text[-5000:],flush=True);raise RuntimeError(name)
  return results[-1]if results else {}
 extractor=out/'extract';run('compile-extractor',['c++','-std=c++17','-O1','-I',ROOT/'native-engine',ROOT/'tests/extract_interface46.cpp','-o',extractor])
 baseline=None
 with zipfile.ZipFile(a.baseline_archive)as z:baseline=z.read('StarDroid-1.8.19/app/src/main/java/org/openbw/androidtest/NativeSurface.java').decode()
 candidate=(SRC/'NativeSurface.java').read_text();template=(ROOT/'tests/MapImport162Test.java.in').read_text();results={}
 for label,surface in [('baseline',baseline),('candidate',candidate)]:
  folder=out/label;folder.mkdir(exist_ok=True);bridge=folder/'NativeBridge.java';bridge.write_text('package org.openbw.androidtest;final class NativeBridge{static byte[] archiveText(String path){return null;}}final class GameLocales149{static String campaignCode(){return "en";}static String installedText(String value){return null;}}\n')
  test=folder/'MapImport162Test.java';methods='\n'.join(method(surface,n)for n in ['mapImportChanged','closeMapImport']);test.write_text(template.replace('/* UI_METHODS */',methods));classes=folder/'classes'
  run(label+'-compile',[a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,bridge,test,*[SRC/(n+'.java')for n in names],ROOT/'tests/MapFiles92Test.java',ROOT/'tests/MapImport92Test.java',ROOT/'tests/ArchiveImportConsumers128Test.java',ROOT/'tests/MapCatalog114Test.java'])
  java=[a.java_home/'bin/java','-Xmx768m','-cp',classes]
  results[label]=run(label+'-import',[*java,'org.openbw.androidtest.MapImport162Test',fixtures,extractor,label])
  if label=='candidate':
   run('retained-worker92',[*java,'org.openbw.androidtest.MapImport92Test']);results['retained2048']=run('retained-2048',[*java,'org.openbw.androidtest.ArchiveImportConsumers128Test',folder/'consumers','-']);results['retainedCatalog']=run('retained-catalog',[*java,'org.openbw.androidtest.MapCatalog114Test'])
 stable=before=={str(p.relative_to(ROOT)):sha(p)for p in tracked}
 report=dict(build=162,passed=stable and all(x['exitCode']==0 for x in steps),sourceSha256=before,baselineSourceSha256=sha(a.baseline_archive),baselineUiSourceSha256=hashlib.sha256(baseline.encode()).hexdigest(),fixtureSha256={p.name:sha(p)for p in fixtures.glob('*.zip')},results=results,steps=steps,extractedUiMethods=['mapImportChanged','closeMapImport'],sourcesStableDuringRun=stable,physicalAndroidTested=False,limitations=['Reporter ZIP was not attached, so its particular rejected member cannot be identified.','Actual Java archive/MPQ metadata/catalog paths and extracted UI callbacks run on the host; Android document-provider primitives are not exercised.','Canonical MPQ extractor reads authored CC0 fixtures, not private user maps. Language selection is fixed to English in the host adapter.','Baseline reproduction replaces only the two UI callback bodies with exact161 versions; current importer/catalog retain their unchanged format admission.'])
 (ROOT/'validation/map-import162.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=report['passed'],results=results)))
 if not report['passed']:raise SystemExit(1)
if __name__=='__main__':main()
