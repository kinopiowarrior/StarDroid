#!/usr/bin/env python3
"""Exercise complete NativeGlue/NativeArt Classic editor restoration using caller-owned assets."""
from pathlib import Path
import argparse,ast,hashlib,json,os,re,subprocess,textwrap,zipfile
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['original-core','installed-core','generation','java-home','json-jar','extractor','baseline-source','output']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/classic-editor147.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 names=['NativeArt','NativeGlue','ClassicMovies140','ClassicLayouts140','ClassicFontCipher','GameLanguage','NativeScenarioText','NativeMapInfo','MapExpansion116','PortText','MenuLabels','CinematicCatalog']
 tracked=[SRC/(n+'.java')for n in names]+[SRC/'NativeSurface.java',Path(__file__),ROOT/'tests/ClassicEditor147Harness.java.in']+[ROOT/'tests'/n for n in ['run_menu_ui140.py','run_ui113.py','run_results46.py','run_menu_recovery.py']]
 before={str(x.relative_to(ROOT)):sha(x)for x in tracked}
 inputs={n:sha(v)for n,v in [('originalCore',a.original_core),('installedCore',a.installed_core),('baselineSource',a.baseline_source),('jsonJar',a.json_jar),('extractor',a.extractor)]}
 targets={'rez/glumain.bin','font/font.gid','glue/mainmenu/editor.smk','glue/mainmenu/editoron.smk'}|{'glue/'+pal+'/'+n+'.pcx'for pal in ['palmm','palnl']for n in ['backgnd','tfont','teffect']}|{prefix+'font'+n+'.fnt'for prefix in ['font/','files/font/']for n in ['8','10','14','16','16x']}
 for kind,mpq in [('original',a.original_core),('imported',a.installed_core)]:
  assets=out/kind; extra=set()
  for name in sorted(targets):
   dest=assets/name;dest.parent.mkdir(parents=True,exist_ok=True)
   q=subprocess.run([str(a.extractor),str(mpq),name,str(dest)],capture_output=True)
   if q.returncode:dest.unlink(missing_ok=True)
   elif name.endswith('.bin'):extra|={x.decode('cp1252').replace('\\','/').lower()for x in re.findall(rb'(?i:glue)[^\x00]*?\.(?i:pcx)',dest.read_bytes())}
  for name in extra-targets:
   dest=assets/name;dest.parent.mkdir(parents=True,exist_ok=True)
   if subprocess.run([str(a.extractor),str(mpq),name,str(dest)],capture_output=True).returncode:dest.unlink(missing_ok=True)
 # The native decoder has separate coverage. Real WebM frames cross only the
 # decoder boundary here; production Movie/Glue still choose frames and geometry.
 frames=out/'frames'; frames.mkdir(exist_ok=True)
 for file in (a.generation/'classic-webm/glue/mainmenu').glob('*.webm'):
  rel=file.relative_to(a.generation); dest=frames/rel; dest.mkdir(parents=True,exist_ok=True)
  if not (dest/'001.png').is_file():
   codec=json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_entries','stream=codec_name','-of','json',str(file)],text=True))['streams'][0]['codec_name']
   subprocess.run(['ffmpeg','-v','error','-c:v','libvpx' if codec=='vp8' else 'libvpx-vp9','-i',str(file),'-threads','1','-y',str(dest/'%03d.png')],check=True,capture_output=True)
  inputs[str(rel)]=sha(file)
 # Retain the project's AWT Android adapter, without changing production Java.
 adapter=(ROOT/'tests/run_menu_ui140.py').read_text(); start=adapter.index(" adapter=(ROOT/'tests/run_ui113.py').read_text()");end=adapter.index(' harness=a.harness.read_text()',start)
 env={'ROOT':ROOT,'SRC':SRC,'ast':ast,'textwrap':textwrap};exec(compile(textwrap.dedent(adapter[start:end]),'<retained Canvas adapter>','exec'),env)
 sources={n:s for n,s in env['sources'].items()if n.startswith('android/')}
 template=(ROOT/'tests/ClassicEditor147Harness.java.in').read_text()
 for section in template.split('// FILE: ')[1:]:
  name,body=section.split('\n',1);sources[name.strip()]=body
 with zipfile.ZipFile(a.baseline_source)as z:baseline=z.read('StarDroid-1.8.4/app/src/main/java/org/openbw/androidtest/NativeGlue.java').decode()
 sources['org/openbw/androidtest/BaselineGlue147.java']=baseline.replace('NativeGlue','BaselineGlue147')
 files=[]
 for name,body in sources.items():
  dest=out/'src'/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(body);files.append(dest)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,files),*[str(SRC/(n+'.java'))for n in names]],check=True)
 args=[a.java_home/'bin/java','-Djava.awt.headless=true','-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.ClassicEditor147Harness',out,a.generation,ROOT/'app/src/main/assets/native/ui-languages.tsv']
 q=subprocess.run(list(map(str,args)),capture_output=True,text=True);(out/'run.log').write_text(q.stdout+q.stderr);print(q.stdout+q.stderr);q.check_returncode();result=json.loads(next(x[7:]for x in q.stdout.splitlines()if x.startswith('RESULT ')))
 assert before=={n:sha(ROOT/n)for n in before},'Sources changed during test'
 routing='glueButton(c, 5, "\\u0004A\\u0001pp Options", () -> activity.runOnUiThread(activity::requestAppOptions));'in(SRC/'NativeSurface.java').read_text()
 assert routing,'App Options handler changed; review route'
 report={'passed':True,'testedBuild':147,'result':result,'sourceSha256':before,'inputSha256':inputs,'appOptionsActionRoute':routing,'sourceUnchangedDuringRun':True,'physicalAndroidTested':False,'renders':{f.name:sha(f)for f in out.glob('*.png')},'scope':'Complete production NativeGlue/NativeArt/ClassicMovies140 and original BIN parser run against real imported/original menu archives. AWT Canvas plus recorded native/HD boundaries; WebM pixels decoded independently with FFmpeg. Verifies missing-layer regression, original offsets, exact restored raster composition, idle/hover flags/loops, hitbox/caption, SD/HD reconstruction, original asset precedence and close. Does not claim Android codec or touchscreen coverage.'}
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
