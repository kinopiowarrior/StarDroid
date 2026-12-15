#!/usr/bin/env python3
"""Exercise complete NativeGlue/NativeArt Carbot Terran hover using caller-owned assets."""
from pathlib import Path
import argparse,ast,hashlib,json,os,re,subprocess,textwrap,zipfile
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['original-core','installed-core','generation','java-home','json-jar','extractor','baseline-source','output']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/carbot-terran-hover148.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 names=['NativeArt','NativeGlue','ClassicMovies140','ClassicLayouts140','ClassicFontCipher','GameLanguage','NativeScenarioText','NativeMapInfo','MapExpansion116','PortText','MenuLabels','CinematicCatalog','RemasteredMenu']
 tracked=[SRC/(n+'.java')for n in names]+[Path(__file__),ROOT/'tests/CarbotTerranHover148Harness.java.in']+[ROOT/'tests'/n for n in ['run_menu_ui140.py','run_ui113.py','run_results46.py','run_menu_recovery.py']]
 before={str(x.relative_to(ROOT)):sha(x)for x in tracked}
 inputs={n:sha(v)for n,v in [('originalCore',a.original_core),('installedCore',a.installed_core),('baselineSource',a.baseline_source),('jsonJar',a.json_jar),('extractor',a.extractor)]}
 targets={'rez/glurdyt.bin','font/font.gid'}|{'glue/'+pal+'/'+n+'.pcx'for pal in ['palrt','palnl']for n in ['backgnd','tfont','teffect']}|{prefix+'font'+n+'.fnt'for prefix in ['font/','files/font/']for n in ['8','10','14','16','16x']}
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
 from PIL import Image
 for rel in ['classic-webm/glue/readyt','classic-webm/glue','hd2/glue/readyt','glue/readyt','carbot/glue/readyt']:
  for file in (a.generation/rel).glob('*.webm'):
   relative=file.relative_to(a.generation); dest=frames/relative; dest.mkdir(parents=True,exist_ok=True)
   if not (dest/'001.png').is_file():
    probe=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-show_format','-of','json',str(file)]));codec=probe['streams'][0]['codec_name']
    subprocess.run(['ffmpeg','-v','error','-c:v','libvpx' if codec=='vp8' else 'libvpx-vp9','-i',str(file),'-vf','fps=4','-threads','1','-y',str(dest/'%03d.png')],check=True,capture_output=True)
    (dest/'duration.txt').write_text(str(round(float(probe['format']['duration'])*1000)))
   inputs[str(relative)]=sha(file)
 for prefix in ['hd2/glue','hd2/carbot/glue']:
  for folder in ['readyt','palrt']:
   for file in (a.generation/prefix/folder).glob('*.dds'):
    dest=out/'textures'/file.relative_to(a.generation);dest=dest.with_suffix('.png');dest.parent.mkdir(parents=True,exist_ok=True)
    if not dest.exists():Image.open(file).save(dest)
    inputs[str(file.relative_to(a.generation))]=sha(file)
 for rel in ['sd/rez/glurdyt.ui.json','rez/flc.json']:inputs[rel]=sha(a.generation/rel)
 # The authored Carbot hover file is a placeholder throughout its entire loop.
 import numpy as np
 placeholder=a.generation/'carbot/glue/readyt/starton.webm'
 process=subprocess.Popen(['ffmpeg','-v','error','-c:v','libvpx-vp9','-i',str(placeholder),'-vf','alphaextract','-pix_fmt','gray','-f','rawvideo','-'],stdout=subprocess.PIPE)
 pixels=0;minimum=255;maximum=0
 while True:
  chunk=process.stdout.read(1024*1024)
  if not chunk:break
  values=np.frombuffer(chunk,dtype=np.uint8);pixels+=len(values);minimum=min(minimum,int(values.min()));maximum=max(maximum,int(values.max()))
 assert process.wait()==0 and maximum==0 and pixels%(790*1159)==0
 blank={'frames':pixels//(790*1159),'width':790,'height':1159,'minimumAlpha':minimum,'maximumAlpha':maximum,'sha256':sha(placeholder)}
 # Retain the project's AWT Android adapter, without changing production Java.
 adapter=(ROOT/'tests/run_menu_ui140.py').read_text(); start=adapter.index(" adapter=(ROOT/'tests/run_ui113.py').read_text()");end=adapter.index(' harness=a.harness.read_text()',start)
 env={'ROOT':ROOT,'SRC':SRC,'ast':ast,'textwrap':textwrap};exec(compile(textwrap.dedent(adapter[start:end]),'<retained Canvas adapter>','exec'),env)
 sources={n:s for n,s in env['sources'].items()if n.startswith('android/')}
 template=(ROOT/'tests/CarbotTerranHover148Harness.java.in').read_text()
 for section in template.split('// FILE: ')[1:]:
  name,body=section.split('\n',1);sources[name.strip()]=body
 with zipfile.ZipFile(a.baseline_source)as z:baseline=z.read('StarDroid-1.8.5/app/src/main/java/org/openbw/androidtest/NativeGlue.java').decode()
 sources['org/openbw/androidtest/BaselineGlue148.java']=baseline.replace('NativeGlue','BaselineGlue148')
 files=[]
 for name,body in sources.items():
  dest=out/'src'/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_text(body);files.append(dest)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-encoding','UTF-8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,files),*[str(SRC/(n+'.java'))for n in names]],check=True)
 args=[a.java_home/'bin/java','-Djava.awt.headless=true','-cp',str(out/'classes')+os.pathsep+str(a.json_jar),'org.openbw.androidtest.CarbotTerranHover148Harness',out,a.generation,ROOT/'app/src/main/assets/native/ui-languages.tsv']
 q=subprocess.run(list(map(str,args)),capture_output=True,text=True);(out/'run.log').write_text(q.stdout+q.stderr);print(q.stdout+q.stderr);q.check_returncode();result=json.loads(next(x[7:]for x in q.stdout.splitlines()if x.startswith('RESULT ')))
 assert before=={n:sha(ROOT/n)for n in before},'Sources changed during test'
 report={'passed':True,'testedBuild':148,'result':result,'sourceSha256':before,'inputSha256':inputs,'sourceUnchangedDuringRun':True,'physicalAndroidTested':False,'renders':{f.name:sha(f)for f in out.glob('*.png')},'carbotBlankHover':blank,'scope':'Complete production NativeGlue/NativeArt/RemasteredMenu/ClassicMovies140 with real imported and original BIN. AWT Canvas, file/texture resolver and decoded-frame boundary adapters. Verifies Carbot blank-hover regression, authored dim/full brightness, continuous animation time, Classic/HD unchanged raster, missing HD fallback and resource closure. No physical Android claim.'}
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
