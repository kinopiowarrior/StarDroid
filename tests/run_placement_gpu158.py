#!/usr/bin/env python3
"""Check production placement-cell overlays with real Mesa GLES and CPU HD."""
from pathlib import Path
import argparse,hashlib,json,os,re,shlex,struct,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def block(text,token):
 start=text.index(token);at=text.index('{',start);level=1;end=at+1
 while level:
  level+=(text[end]=='{')-(text[end]=='}');end+=1
 return text[start:end]
def prepare_snow158(mpq_dir,out,compiler):
 from PIL import Image
 private=out/'private';private.mkdir(exist_ok=True)
 extractor=private/'extract';subprocess.run([compiler,'-std=c++17','-O2','-I'+str(ROOT/'native-engine'),str(ROOT/'tests/native_mission_extract.cpp'),'-o',str(extractor)],check=True,capture_output=True)
 inputs={};archives={}
 for local,internal in {'ice.wpe':'tileset/Ice.wpe','red.pcx':'tileset/Ice/red.pcx','green.pcx':'tileset/Ice/green.pcx','ice.vr4':'tileset/Ice.vr4','ice.vx4':'tileset/Ice.vx4'}.items():
  for name in ['patch_rt.mpq','BrooDat.mpq','StarDat.mpq']:
   archive=mpq_dir/name
   if not archive.is_file():continue
   r=subprocess.run([str(extractor),str(archive),internal,str(private/local)],capture_output=True,text=True)
   if r.returncode==0:
    if name not in archives:archives[name]=sha(archive)
    inputs[local]={'archive':name,'resource':internal,'sha256':sha(private/local)};break
  else:raise RuntimeError('Original snow resource missing: '+internal)
 for color in ('red','green'):
  im=Image.open(private/(color+'.pcx'));assert im.mode=='P' and im.size==(256,1);(private/(color+'.map')).write_bytes(im.tobytes())
 vr=(private/'ice.vr4').read_bytes();vx=(private/'ice.vx4').read_bytes();snow=bytearray(320*192)
 for y in range(192):
  for x in range(320):
   tile=1+((x//32)*7+(y//32)*11)%48;code=struct.unpack_from('<H',vx,tile*32+((y%32)//8*4+(x%32)//8)*2)[0]
   snow[y*320+x]=vr[(code>>1)*64+(y%8)*8+(7-x%8 if code&1 else x%8)]
 (private/'snow-indexed.bin').write_bytes(snow)
 return private,{'archives':archives,'resources':inputs,'decodedPaletteMapsAndTerrainSha256':{n:sha(private/n)for n in ['red.map','green.map','snow-indexed.bin']},'decoder':'Production MPQ reader; Pillow PCX index decoding; VX4/VR4 tile assembly in this runner; actual RGB palette. Synthetic ghost and obstruction silhouette only.'}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--mpq-dir',type=Path);p.add_argument('--include',type=Path,default=ROOT/'build-native/lighting151/include');p.add_argument('--output',type=Path,default=ROOT/'build-native/placement-gpu158');p.add_argument('--report',type=Path,default=ROOT/'validation/placement-gpu158.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 sandbox=ROOT/'native-engine/web/sandbox.h';ui=ROOT/'native-engine/ui/ui.h';template=ROOT/'tests/placement_gpu158.cpp.in'
 s=sandbox.read_text();u=ui.read_text()
 parts={'/* INDEXED_WRITES */':block(u,'inline void put_indexed(')+'\n'+block(u,'inline void fill_indexed('),'/* NEAREST_COLOR */':block(s,'\tint nearest_palette_color('),'/* BUILD_LUTS */':block(s,'    void build_placement_luts158('),'/* TILE_MASK */':block(s,'    struct PlacementTiles156 {')+';','/* LINE_RECTANGLE */':block(u,'\tvoid line_rectangle('),'/* DRAW_TILES */':block(s,'    void draw_placement_tiles156(')}
 text=template.read_text()
 for token,value in parts.items():assert text.count(token)==1;text=text.replace(token,value)
 source=out/'placement_gpu158.cpp';source.write_text(text);exe=out/'placement-gpu158'
 compiler=os.environ.get('CXX','g++');flags=['-std=c++17','-O2','-g0','-pthread','-DUSE_OZONE','-I'+str(a.include.resolve()),'-I'+str(ROOT/'tests')]
 units=[source,ROOT/'native/gpu_renderer.cpp'];dependencies={Path(__file__).resolve(),sandbox,ui,template,ROOT/'patches/native-placement158.patch',ROOT/'scripts/prepare_native.py'}
 raw=subprocess.check_output([compiler,*flags,'-MM','-MT','deps',*map(str,units)],text=True,cwd=ROOT)
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):
   f=(ROOT/name).resolve()
   if f!=source:dependencies.add(f)
 if a.mpq_dir:
  units_for_extract=[ROOT/'tests/native_mission_extract.cpp'];raw=subprocess.check_output([compiler,'-std=c++17','-I'+str(ROOT/'native-engine'),'-MM','-MT','deps',*map(str,units_for_extract)],text=True,cwd=ROOT)
  for line in raw.replace('\\\n',' ').splitlines():
   for name in shlex.split(line.partition(':')[2]):dependencies.add((ROOT/name).resolve())
 def binding():return {str(f.relative_to(ROOT)):sha(f) for f in sorted(dependencies) if f.is_relative_to(ROOT)}
 before=binding();private_input=None;snow_path=None
 if a.mpq_dir:snow_path,private_input=prepare_snow158(a.mpq_dir.resolve(),out,compiler)
 start=time.monotonic();r=subprocess.run([compiler,*flags,*map(str,units),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(exe)],capture_output=True,text=True,cwd=ROOT);(out/'compile.log').write_text(r.stdout+r.stderr)
 if r.returncode:raise RuntimeError(r.stderr[-8000:])
 compile_seconds=time.monotonic()-start;start=time.monotonic();r=subprocess.run([str(exe),str(out)]+([str(snow_path)]if snow_path else[]),capture_output=True,text=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),timeout=120);(out/'run.log').write_text(r.stdout+r.stderr)
 if r.returncode:raise RuntimeError(r.stdout[-4000:]+r.stderr[-4000:])
 result=json.loads(next(line[7:]for line in r.stdout.splitlines()if line.startswith('RESULT ')));assert result['passed'] and result['cases']==(47 if a.mpq_dir else 44) and result['negativeControls']==6 and result['lighterComparisons']==(5 if a.mpq_dir else 4)
 assert before==binding(),'Sources changed during GPU validation'
 report={'passed':True,'privateOriginalSnowInput':private_input,'sourceSha256':before,'generatedSourceSha256':sha(source),'executableSha256':sha(exe),'logSha256':sha(out/'run.log'),'extractedProductionSha256':{key:hashlib.sha256(value.encode()).hexdigest()for key,value in parts.items()},'compileSeconds':compile_seconds,'runSeconds':time.monotonic()-start,'result':result,'scope':'Exact production placement-cell drawing compiled over the production CPU DetailPlane and real GLES gpu_renderer. Forty-four synthetic full-frame comparisons cover Classic/HD, clear/partial/moving/all-blocked masks, cleared-red recovery with stationary cursor, padded rows, edge and HUD clipping, synthetic opaque terrain and translucent HD ghost. Independent per-pixel oracles verify continuous filled cells without lines, hatching or opaque borders. Six negative controls reject the old outline/hatch or157 heavy wash. Four independent baseline-distance comparisons require a lighter overlay. The ghost fixture includes both production144-alpha image and64-alpha solid passes beneath the cell wash. With private MPQs, three additional Classic comparisons use original Ice terrain, palette and red/greenPCX remaps; an independent original-palette per-pixel oracle and fifth lighter-distance comparison cover the result.','limits':['Synthetic masks, HD imagery and ghost silhouettes; optional privateMPQ tests use original Ice terrain/palette/remaps. This validates rendering andHDcoverage ordering, not engine obstruction classification.','Mesa software GLES correctness only; no physical Android driver or phone performance claim.']}
 from PIL import Image,ImageDraw
 panels=[]
 for mode in ('classic','hd'):
  row=[]
  for label in ('base','before157','after158'):
   p=out/(mode+'-'+label+'.ppm');im=Image.open(p).convert('RGB');im.resize((471,297),Image.Resampling.NEAREST).save(out/(mode+'-'+label+'.png'))
   panel=Image.new('RGB',(491,337),(24,24,24));panel.paste(im.resize((471,297),Image.Resampling.NEAREST),(10,30));ImageDraw.Draw(panel).text((10,8),mode+' '+label,fill=(255,255,255));row.append(panel)
  strip=Image.new('RGB',(1473,337));[strip.paste(im,(491*i,0)) for i,im in enumerate(row)];panels.append(strip)
 sheet=Image.new('RGB',(1473,674));[sheet.paste(im,(0,337*i))for i,im in enumerate(panels)];sheet.save(out/'transparency-comparison.png')
 scene=Image.new('RGB',(1480,1040),(24,24,24));draw=ImageDraw.Draw(scene)
 for row,mode in enumerate(('classic','hd')):
  for col,label in enumerate(('before157','after158')):
   im=Image.open(out/('scene-'+mode+'-'+label+'.ppm')).convert('RGB');im=im.resize((720,480),Image.Resampling.NEAREST)
   scene.paste(im,(10+col*740,30+row*520));draw.text((10+col*740,8+row*520),mode+' '+label+' | synthetic scene, production overlay',fill=(255,255,255))
 scene.save(out/'scene-transparency-comparison.png')
 if a.mpq_dir:
  snow=Image.new('RGB',(1980,420),(24,24,24));draw=ImageDraw.Draw(snow)
  for column,label in enumerate(('base','before157','after158')):
   im=Image.open(out/('original-snow-'+label+'.ppm')).convert('RGB').resize((640,384),Image.Resampling.NEAREST)
   snow.paste(im,(column*660+10,30));draw.text((column*660+10,8),'Original Ice palette/terrain | '+label,fill='white')
  snow.save(out/'original-snow-comparison.png')
 report['captures']={p.name:sha(p)for p in out.glob('*.png')}
 a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
