#!/usr/bin/env python3
"""Exercise original campaign-script syntax and actual story routing in all graphics modes.

Supply a folder of original scripts/PCX files (private, never packaged). Without
--original-assets only noncopyright test captions in the documented original
format are used. --baseline-parser reproduces the 151 regression; --prior-source
runs the former Classic loader directly from an original source archive.
"""
from pathlib import Path
import argparse,hashlib,importlib.util,json,os,re,shutil,subprocess,zipfile
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--original-assets',type=Path)
 p.add_argument('--baseline-parser',type=Path)
 p.add_argument('--prior-source',type=Path)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/story152/check')
 p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/test-deps/json.jar')
 p.add_argument('--build',type=int,default=152)
 p.add_argument('--report',type=Path)
 a=p.parse_args();out=a.output;out.mkdir(parents=True,exist_ok=True)
 spec=importlib.util.spec_from_file_location('extract',ROOT/'tests/run_lobby_ui94.py');extract=importlib.util.module_from_spec(spec);spec.loader.exec_module(extract)
 def method(s,name):
  try:return extract.method(s,name)
  except RuntimeError:
   starts=list(re.finditer(r'^  static [^{}\n;]+\b'+name+r'\(',s,re.M))
   if not starts:raise
   return '\n'.join(extract.extract_method(s,m)for m in starts)
 assets=out/'assets';gen=out/'generation';cases=[];originals={}
 def write(slot,name,data):
  dest=assets/str(slot)/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data)
 # These are command-only fixtures, with no retail story prose or art.
 background='glue/palta/blank.pcx';tint='glue/palta/tfont.pcx';pcx=bytes([10])+bytes(127)
 for slot in [7,8]:
  write(slot,background,pcx);write(slot,tint,pcx)
 missions=json.loads((ROOT/'app/src/main/assets/native/missions.json').read_text())
 groups={}
 for row in missions:
  if row.get('opening'):groups.setdefault((8 if row['game']=='broodwar'else 7,row['opening']),[]).append(row['id'])
 for (slot,opening),ids in groups.items():
  caption='Test opening: '+', '.join(ids)
  script='</COMMENT Original campaign command grammar>\r\n</FADESPEED 100>\r\n</DISPLAYTIME 5000>\r\n</BACKGROUND '+background.replace('/','\\')+'>\r\n</FONTCOLOR '+tint.replace('/','\\')+'>\r\n</SCREENLOWERLEFT>\r\n'+caption+'\r\n</PAGE>\r\n'
  write(slot,opening,script.encode('cp1252'))
  # Reflect installed localized plain scripts used by HD and Carbot fallback.
  dest=gen/'locales/enus/assets'/opening;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(script)
 for row in missions:
  if row.get('opening'):cases.append({'opening':row['opening'],'expansion':row['game']=='broodwar','mission':row['id']})
 # Both retail final mission codes enter their epilogue after the movie.
 for slot,opening,code in ((7,'rez/epilog.txt',210),(8,'rez/epilogx.txt',510)):
  page=lambda caption:'</BACKGROUND '+background+'>\n</FONTCOLOR '+tint+'>\n</SCREENLEFT>\n'+caption+'\n</PAGE>\n'
  write(slot,opening,(page('First epilogue page')+page('Last epilogue page')).encode('ascii'))
  cases.append({'opening':opening,'expansion':slot==8,'ending':code})
 # Keep one genuine HD grammar fixture to show why first chapter movies survived.
 first='rez/estt0t_hd.txt';dest=gen/'locales/enus/assets'/first;dest.parent.mkdir(parents=True,exist_ok=True)
 dest.write_text('</VIDEO interstitials/test.webm>\n</TEXTBOX>\n</DISPLAYTIME 0>\nIllustrated chapter test\n</PAGE>\n')
 clip=gen/'interstitials/test.webm';clip.parent.mkdir(parents=True,exist_ok=True);clip.write_bytes(b'host movie-existence sentinel')
 for row in cases:
  if row['opening']=='rez/estt0t.txt':row['illustrated']=True
 if a.original_assets:
  for script in sorted((a.original_assets/'rez').glob('*.txt')):
   name='rez/'+script.name.lower();data=script.read_bytes();originals[name]=sha(script)
   # Keep original byte sequences unchanged under a separate namespace.
   logical='rez/original152-'+script.name.lower();write(7,logical,data)
   text=data.decode('cp1252')
   for resource in re.findall(r'</(?:BACKGROUND|FONTCOLOR)\s+([^>]+)>',text):
    path=resource.replace('\\','/').lower();f=a.original_assets/path
    if not f.is_file():raise RuntimeError('Missing original artwork '+str(f))
    originals[path]=sha(f);write(7,path,f.read_bytes())
   cases.append({'opening':logical,'expansion':False,'original':True})
 (out/'cases.json').write_text(json.dumps(cases,indent=2))
 # Compile true production catalogue and locale classes. Only platform/native
 # archive boundaries and bitmap/font operations use explicit host adapters.
 package=out/'src/org/openbw/androidtest';package.mkdir(parents=True,exist_ok=True)
 stubs={
 'NativeBridge.java':'package org.openbw.androidtest;class NativeBridge {static byte[] archiveText(String p){return null;}}',
 'NearbyProtocol.java':'package org.openbw.androidtest;class NearbyProtocol {static final int MAX_MAP=64*1024*1024;}',
 'NativeMapArchive.java':'package org.openbw.androidtest;class NativeMapArchive {static void inspect(java.io.File f,long max){throw new AssertionError("unused");}}'}
 for name,s in stubs.items():(package/name).write_text(s)
 names='ImportGeneration160 LaunchTiming205 CampaignVoiceIndex207 LocaleAvailability150 GameLocales149 InstalledLanguageKeys149 GameLanguage NativeScenarioText NativeMapInfo MapExpansion116 PortText StockText143 ClassicLayouts140 NativeData ProjectFiles CampaignData CampaignCatalog'.split()
 sources=[SRC/(n+'.java')for n in names]
 tracked=sources+[SRC/'StoryScript151.java',SRC/'NativeSurface.java',SRC/'RemasteredStory.java',Path(__file__).resolve(),ROOT/'tests/StoryRecovery152Harness.java.in',ROOT/'tests/StoryLocales151Test.java',ROOT/'tests/run_lobby_ui94.py',ROOT/'app/src/main/assets/native/missions.json',ROOT/'app/src/main/assets/native/ui-languages.tsv',ROOT/'app/src/main/assets/native/game-ui-languages143.tsv']
 before={str(path.relative_to(ROOT)):sha(path)for path in tracked}
 surface=(SRC/'NativeSurface.java').read_text();story=(SRC/'RemasteredStory.java').read_text()
 template=(ROOT/'tests/StoryRecovery152Harness.java.in').read_text()
 story_methods='\n'.join(method(story,n)for n in ['open','parse','locale','asset','next','close'])
 surface_methods=['loadStory','loadStoryPages','refreshStoryArtwork141','closeStory127','finishStory127','nextStory','afterVictoryMovie127']
 variants=[('current',surface,SRC/'StoryScript151.java',False)]
 if a.baseline_parser:variants.append(('broken151',surface,a.baseline_parser,True))
 if a.prior_source:
  with zipfile.ZipFile(a.prior_source)as z:
   n=next(n for n in z.namelist()if n.endswith('/app/src/main/java/org/openbw/androidtest/NativeSurface.java'));old=z.read(n).decode()
  # Only the former parser/loader is compared; current graphics adapters and
  # current method lifecycle are identical in both compiled variants.
  prior=surface.replace(method(surface,'loadStory'),method(old,'loadStory'))
  variants.append(('pre151',prior,SRC/'StoryScript151.java',False))
 results={}
 for name,s,parser,broken in variants:
  folder=out/name;folder.mkdir(exist_ok=True)
  harness=template.replace('/* STORY_METHODS */',story_methods).replace('/* SURFACE_METHODS */','\n'.join(method(s,n)for n in surface_methods))
  target=folder/'StoryRecovery152Harness.java';target.write_text(harness)
  subprocess.run(['javac','--release','8','-cp',str(a.json_jar),'-d',str(folder/'classes'),str(target),str(parser),*map(str,sources),*map(str,package.glob('*.java'))],check=True)
  run=subprocess.run(['java','-cp',str(folder/'classes')+':'+str(a.json_jar),'org.openbw.androidtest.StoryRecovery152Harness',str(out),'broken'if broken else'current'],text=True,capture_output=True)
  print(name,run.stdout+run.stderr);run.check_returncode();results[name]=json.loads(next(x[7:]for x in run.stdout.splitlines()if x.startswith('RESULT ')))
 # Retain the independent selected-language regression using the newly compiled
 # parser/catalogue; do not rewrite its historical build151 report.
 current=out/'current/classes';locale_test=ROOT/'tests/StoryLocales151Test.java'
 subprocess.run(['javac','--release','8','-cp',str(current)+':'+str(a.json_jar),'-d',str(current),str(locale_test)],check=True)
 locale_fixtures=out/'locale-fixtures';shutil.rmtree(locale_fixtures,ignore_errors=True)
 locale_run=subprocess.run(['java','-cp',str(current)+':'+str(a.json_jar),'org.openbw.androidtest.StoryLocales151Test',str(locale_fixtures),str(ROOT/'app/src/main/assets/native/ui-languages.tsv'),str(ROOT/'app/src/main/assets/native/game-ui-languages143.tsv')],text=True,capture_output=True)
 print('locale',locale_run.stdout+locale_run.stderr);locale_run.check_returncode()
 results['retainedLocaleRegression']=json.loads(next(x[7:]for x in locale_run.stdout.splitlines()if x.startswith('RESULT ')))
 assert before=={str(path.relative_to(ROOT)):sha(path)for path in tracked},'Source changed during validation'
 report={'passed':True,'build':a.build,'results':results,'originalAssetSha256':originals,'catalogueMissions':sum(bool(x.get('opening'))for x in missions),'distinctOpeningPaths':len(groups),'originalScripts':sum(x.get('original',False)for x in cases),'graphicsModes':['Classic','Remastered','Carbot'],'sourceSha256':before,'physicalAndroidTested':False,'scope':'Production parser, opening selection and story-to-briefing navigation through exact extracted production methods. Original demo scripts and PCX byte signatures checked when supplied. Full mission catalogue routes use noncopyright captions in documented original syntax. HD decoder and pixel rendering are host-adapted; no physical Android or complete retail script corpus is claimed.','syntaxReference':'https://wiki.staredit.net/wiki/Modding_Files_Overview#TXT'}
 if a.baseline_parser:report['baselineParserSha256']=sha(a.baseline_parser)
 if a.prior_source:report['pre151SourceArchiveSha256']=sha(a.prior_source)
 (a.report or ROOT/'validation/story-recovery152.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
