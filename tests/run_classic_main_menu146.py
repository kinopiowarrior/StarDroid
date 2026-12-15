#!/usr/bin/env python3
"""Compare fresh/previously converted Classic main-menu layout with caller-owned original BIN."""
from pathlib import Path
import argparse,hashlib,json,subprocess,zipfile,re
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def block(source,start):
 at=source.index(start);brace=source.index('{',at);depth=1;end=brace+1
 while depth:
  if source[end]=='{':depth+=1
  elif source[end]=='}':depth-=1
  end+=1
 return source[at:end]
def method(source,name):
 m=re.search(r'(?m)^  (?:(?:private|public|protected|static|final) +)*[\w.<>\[\]]+ +'+re.escape(name)+r'\([^)]*\) *\{',source)
 if not m:raise ValueError("Missing method "+name)
 return block(source,m.group(0))
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['java-home','json-jar','original-bin','retail-layout','retail-labels','baseline-source','output']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--installed-mpq',type=Path,help='Freshly imported STARDAT.MPQ to compare with independent conversion')
 p.add_argument('--extractor',type=Path,help='Compiled tests/extract_interface46.cpp for the installed-core comparison')
 p.add_argument('--report',type=Path,default=ROOT/'validation/classic-main-menu146.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 if bool(a.installed_mpq)!=bool(a.extractor):p.error('--installed-mpq and --extractor must be supplied together')
 assert not out.is_relative_to(ROOT),'Owned assets stay outside source'
 with zipfile.ZipFile(a.baseline_source) as z:baseline=z.read('StarDroid-1.8.3/app/src/main/java/org/openbw/androidtest/NativeGlue.java').decode()
 glue=(SRC/'NativeGlue.java').read_text();art=(SRC/'NativeArt.java').read_text();template=ROOT/'tests/MainMenu146Harness.java.in'
 methods=['mainMenuControls140','slideDistance','shift','campaignChoice','labelVisible','labelCaption','labelFont','labelX','labelWidth']
 target=out/'MainMenu146Harness.java';target.write_text(template.read_text().replace('/* PRODUCTION_GLUE */','\n'.join(method(glue,n)for n in methods)).replace('/* BASELINE_GLUE */',method(baseline,'mainMenuControls140').replace('mainMenuControls140','baselineMainMenuControls140')))
 native='package org.openbw.androidtest;import java.util.*;import java.nio.charset.*;class NativeArt {\n'+art[art.index('  static int u16'):art.index('  static String[] tbl')]
 native+='\n'.join(block(art,'  static final class '+n)for n in ['Widget','Anim','Dialog'])
 native+='''\nstatic class Font {final int height;Font(int h){height=h;}List<String>lines(String s,int w){return Arrays.asList(s);}int measure(String s){return clean(s).length()*8;}void draw(Canvas c,String s,float x,float y,int w,int align,int color,int ignored){c.trace.add(clean(s)+"@"+(c.x+x*c.sx)+","+(c.y+y*c.sy)+" width="+(w*c.sx)+" height="+height+" align="+align+" color="+color);}}\n}\n'''
 (out/'NativeArt.java').write_text(native)
 files=[SRC/(n+'.java')for n in ['ClassicLayouts140','GameLanguage','NativeScenarioText','NativeMapInfo','MapExpansion116','PortText']]
 tracked=files+[SRC/'NativeArt.java',SRC/'NativeGlue.java',template,ROOT/'tests/Menus140Harness.java.in',Path(__file__)];before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
 classes=out/'classes';classes.mkdir(exist_ok=True);subprocess.run([str(a.java_home/'bin/javac'),'-encoding','UTF-8','-cp',str(a.json_jar),'-d',str(classes),*map(str,files),str(out/'NativeArt.java'),str(target)],check=True)
 r=subprocess.run([str(a.java_home/'bin/java'),'-ea','-cp',str(classes)+':'+str(a.json_jar),'org.openbw.androidtest.MainMenu146Harness',str(a.original_bin),str(a.retail_layout),str(a.retail_labels),str(out)],capture_output=True,text=True);print(r.stdout+r.stderr,end='');r.check_returncode();result=json.loads(next(x[7:]for x in r.stdout.splitlines()if x.startswith('RESULT ')))
 assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Sources changed during run'
 report={'passed':True,'build':146,'result':result,'physicalAndroid':False,'sourceSha256':before,'baselineArchiveSha256':sha(a.baseline_source),'inputSha256':{n:sha(v)for n,v in [('originalBIN',a.original_bin),('retailJSON',a.retail_layout),('retailLabels',a.retail_labels)]},'captionTrace':{n:(out/(n+'.txt')).read_text().strip()for n in ['caption-before','caption-after','caption-original']},'scope':'Production retail JSON converter and extracted unchanged NativeArt BIN parser/Widget plus NativeGlue layout/caption/hit geometry methods. Caller-owned original BIN and retail JSON; recording Canvas/font boundary proves matching placement, HD dock, mode toggles and old imported-layout repair. No actual artwork raster or physical Android rendering claim.'}
 if a.installed_mpq:
  installed=out/'glumain-installed.bin';subprocess.run([str(a.extractor),str(a.installed_mpq),'rez/glumain.bin',str(installed)],check=True)
  assert installed.read_bytes()==(out/'glumain-converted.bin').read_bytes(),'Installed main-menu BIN differs from tested converter output'
  report['freshInstalledCore']={'matchesTestedConversion':True,'archiveSha256':sha(a.installed_mpq),'glumainBinSha256':sha(installed),'extractorSha256':sha(a.extractor)}
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
