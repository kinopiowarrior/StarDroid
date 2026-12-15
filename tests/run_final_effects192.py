#!/usr/bin/env python3
"""Matched full-runtime effect captures using caller-owned assets and real Mesa GLES.

--run compiles and executes both source trees. Without --run, verify the already
completed closed runs and their source checkpoints, then collect the report.
"""
from pathlib import Path
import argparse,csv,hashlib,json,os,subprocess,time
from PIL import Image,ImageDraw,ImageChops
ROOT=Path(__file__).resolve().parents[1]
def sha(p):
 h=hashlib.sha256()
 with Path(p).open('rb')as f:
  for b in iter(lambda:f.read(4<<20),b''):h.update(b)
 return h.hexdigest()
def sources(root):
 files=[root/'scripts/prepare_native.py']
 for folder in ['native','native-engine','vendor/libsmacker','patches']:
  files.extend(p for p in(root/folder).rglob('*')if p.is_file())
 return {str(p.relative_to(root)):sha(p)for p in sorted(files)}
def run_case(root,out,a):
 out.mkdir(parents=True,exist_ok=True)
 assert not any(out.iterdir()),'Fresh output required for --run'
 snapshot=sources(root)
 if root==ROOT:snapshot.update({str(p.relative_to(ROOT)):sha(p)for p in[ROOT/'tests/native_final_effects192.cpp',ROOT/'tests/native_final_effects_extra192.cpp',ROOT/'tests/gpu132_egl.h']})
 (out/'source-checkpoint.json').write_text(json.dumps(snapshot,indent=2))
 subprocess.run(['gcc','-O2','-c',root/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],check=True)
 cmd=['g++','-std=c++17','-O0','-g0','-pthread','-DUSE_OZONE','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-I'+str(a.gles_include),*['-I'+str(root/'native-engine'/d)for d in['','ui','web']],f'-DEFFECT_GPU_HEADER="{root}/native/gpu_renderer.h"',f'-DEFFECT_RUNTIME="{root}/native/runtime.cpp"',str(ROOT/('tests/native_final_effects_extra192.cpp' if root==ROOT else 'tests/native_final_effects192.cpp')),str(root/'native/generated/wasm_backend.cpp'),str(root/'native/gpu_renderer.cpp'),str(out/'smacker.o'),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(out/'effects')]
 (out/'command.json').write_text(json.dumps(cmd))
 with(out/'compile.log').open('w')as f:subprocess.run(cmd,stdout=f,stderr=subprocess.STDOUT,check=True)
 started=time.time()
 with(out/'run.log').open('w')as f:
  process=subprocess.run([out/'effects',a.core,a.assets,a.assets/'carbot-render141',ROOT/'app/src/main/assets/native/weave.scx',out/'captures'],cwd=ROOT,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),stdout=f,stderr=subprocess.STDOUT,timeout=1200)
 (out/'process.json').write_text(json.dumps({'exitCode':process.returncode,'elapsedSeconds':time.time()-started,'completed':True},indent=2))
 process.check_returncode()
 if root==ROOT:
  started=time.time()
  with(out/'lighting.log').open('w')as f:lighting_process=subprocess.run([out/'effects','--lighting',a.core,a.assets,a.assets/'carbot-render141',ROOT/'app/src/main/assets/native/weave.scx',out/'lighting'],cwd=ROOT,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),stdout=f,stderr=subprocess.STDOUT,timeout=300)
  (out/'lighting-process.json').write_text(json.dumps({'exitCode':lighting_process.returncode,'elapsedSeconds':time.time()-started,'completed':True},indent=2))
  lighting_process.check_returncode()
 for n,h in snapshot.items():assert sha(root/n)==h,n

def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['baseline-root','before','after','assets','core','gles-include']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--owned-source',type=Path);p.add_argument('--owned-checkpoint',type=Path)
 p.add_argument('--run',action='store_true');p.add_argument('--report',type=Path,default=ROOT/'validation/final-effects192.json');a=p.parse_args()
 for n in ['baseline_root','before','after','assets','core','gles_include']:setattr(a,n,getattr(a,n).resolve())
 assert not a.before.is_relative_to(ROOT)and not a.after.is_relative_to(ROOT)
 if a.run:
  run_case(a.baseline_root,a.before,a);run_case(ROOT,a.after,a)
 input_checkpoint={}
 if a.owned_checkpoint:
  assert a.owned_source,'--owned-source required with --owned-checkpoint'
  input_checkpoint=json.loads(a.owned_checkpoint.read_text())
  for n,h in input_checkpoint.items():assert sha(a.owned_source/n)==h,('Original owned input changed',n)
 fixture=[ROOT/'tests/native_final_effects192.cpp',ROOT/'tests/gpu132_egl.h',Path(__file__),ROOT/'app/src/main/assets/native/weave.scx']
 bound={str(f.relative_to(ROOT)):sha(f)for f in fixture};runs=[]
 for root,out in [(a.baseline_root,a.before),(ROOT,a.after)]:
  snapshot=json.loads((out/'source-checkpoint.json').read_text())
  for n,h in snapshot.items():assert sha(root/n)==h,(out,n,'source changed')
  if root==ROOT:bound.update(snapshot)
  result=json.loads(next(s[7:]for s in(out/'run.log').read_text().splitlines()if s.startswith('RESULT ')))
  assert result['passed']and result['realGLES']and 'llvmpipe' in result['renderer']
  rows=list(csv.DictReader((out/'captures/samples.tsv').open(),delimiter='\t'))
  images=list(csv.DictReader((out/'captures/images.tsv').open(),delimiter='\t'))
  captures={f.name:sha(f)for f in sorted((out/'captures').glob('*.ppm'))}
  runs.append({'result':result,'rows':rows,'images':images,'captures':captures,'executableSha256':sha(out/'effects'),'sourceSnapshotSha256':sha(out/'source-checkpoint.json'),'runLogSha256':sha(out/'run.log'),'compileLogSha256':sha(out/'compile.log'),'commandSha256':sha(out/'command.json')})
 process=json.loads((a.after/'process.json').read_text());assert process['completed']and process['exitCode']==0
 lighting_process=json.loads((a.after/'lighting-process.json').read_text());assert lighting_process['completed']and lighting_process['exitCode']==0
 lighting=json.loads(next(line[7:]for line in(a.after/'lighting.log').read_text().splitlines()if line.startswith('RESULT ')));assert lighting['passed']and lighting['cases']==6
 b,c=runs;keys=lambda rs:[tuple(r[k]for k in ['style','case','tick'])for r in rs]
 assert keys(b['rows'])==keys(c['rows'])
 assert b['images']==c['images'],'Render changes altered live iscript images/modifiers/animation'
 identity=['style','case','tick','state','image','modifier','remap','pose','data1']
 for x,y in zip(b['rows'],c['rows']):
  assert [x[k]for k in identity]==[y[k]for k in identity]
  assert int(y['max_cpu_gpu'])<=3,(y,'CPU/GPU mismatch')
  assert float(y['mean_cpu_gpu'])<.05,(y,'CPU/GPU mean mismatch')
 assert set(b['captures'])==set(c['captures'])
 # Changed pixels must stay inside the isolated effect's combined before/after bounds.
 for x,y in zip(b['rows'],c['rows']):
  n=f"{y['style']}-{y['case']}-{y['tick']}-cpu.ppm"
  if n not in c['captures']or b['captures'][n]==c['captures'][n]:continue
  changed=ImageChops.difference(Image.open(a.before/'captures'/n),Image.open(a.after/'captures'/n)).getbbox()
  assert changed and changed[0]>=min(int(x['left']),int(y['left']))and changed[1]>=min(int(x['top']),int(y['top']))and changed[2]<=max(int(x['right']),int(y['right']))+1 and changed[3]<=max(int(x['bottom']),int(y['bottom']))+1,('Changed pixels outside effect',n,changed)
 assert not any(r['modifier']=='17'and int(r['tick'])>=140 for r in c['images']),'Warp glow remains after construction'
 classic=[n for n in b['captures']if n.startswith('Classic-')]
 assert all(b['captures'][n]==c['captures'][n]for n in classic),'Classic pixels changed'
 for style in ['HD','Carbot']:
  for kind in ['nexus-warp','pylon-warp','gateway-warp']:
   for tick in [140,200,280]:
    for renderer in ['cpu','gpu']:
     n=f'{style}-{kind}-{tick}-{renderer}.ppm';assert b['captures'][n]==c['captures'][n],('Completed normal sprite changed',n)
  for kind,t in [('disruption-web',480),('dark-swarm',1024)]:
   rows=[r for r in c['rows']if r['style']==style and r['case']==kind and int(r['tick'])==t]
   assert len(rows)==1 and int(rows[0]['state'])==-1 and int(rows[0]['ink'])==0,'Spell pixels remain after cleanup'
  for kind in ['nexus-warp','pylon-warp','gateway-warp','disruption-web','dark-swarm']:
   n=f'{style}-{kind}-24-cpu.ppm';assert b['captures'][n]!=c['captures'][n],('Target effect unchanged',n)
  for kind in ['nexus-warp','pylon-warp','gateway-warp']:
   assert any(r['style']==style and r['case']==kind and r['modifier']=='12'for r in c['images'])
   assert any(r['style']==style and r['case']==kind and r['modifier']=='17'for r in c['images'])
 for r in c['rows']:
  if r['case'] in ['dark-swarm','disruption-web']and int(r['ink']):assert 0<int(r['left'])<=int(r['right'])<767 and 0<int(r['top'])<=int(r['bottom'])<767,('Effect evidence clipped',r)
 # Small comparison sheets; each column uses an identical scene and simulation tick.
 sheets=[]
 for style in ['HD','Carbot']:
  samples=[('nexus-warp',24,'Mapped construction'),('nexus-warp',48,'Phase-in glow'),('nexus-warp',140,'Completed building'),('disruption-web',24,'Disruption Web'),('dark-swarm',24,'Dark Swarm')]
  sheet=Image.new('RGB',(960,len(samples)*345),'#11151b');draw=ImageDraw.Draw(sheet)
  for row,(kind,t,label)in enumerate(samples):
   for col,(folder,renderer,title)in enumerate([(a.before,'cpu','Before CPU'),(a.after,'cpu','After CPU'),(a.after,'gpu','After GLES')]):
    f=folder/'captures'/f'{style}-{kind}-{t}-{renderer}.ppm';im=Image.open(f).resize((320,320),Image.Resampling.LANCZOS);sheet.paste(im,(col*320,row*345+25));draw.text((col*320+6,row*345+5),f'{style} {label} {t}: {title}',fill='white')
  dest=a.after/(style+'-comparison.png');sheet.save(dest);sheets.append({'file':dest.name,'sha256':sha(dest)})
 sheet=Image.new('RGB',(960,690),'#11151b');draw=ImageDraw.Draw(sheet)
 for row,style in enumerate(['HD','Carbot']):
  for col,kind in enumerate(['nexus-warp','pylon-warp','gateway-warp']):
   f=a.after/'captures'/f'{style}-{kind}-24-cpu.ppm';sheet.paste(Image.open(f).resize((320,320),Image.Resampling.LANCZOS),(col*320,row*345+25));draw.text((col*320+6,row*345+5),f'{style} {kind} tick 24',fill='white')
 dest=a.after/'building-warp-comparison.png';sheet.save(dest);sheets.append({'file':dest.name,'sha256':sha(dest)})
 assets={}
 for label,folder in [('normal',a.assets),('carbot',a.assets/'carbot-render141')]:
  files=list(folder.glob('main_*.anim'))+[folder/'images.rel']
  files += list((folder/'hd2/tileset').glob('*desert*'))
  for f in files:
   if f.is_file():assets[label+'/'+str(f.relative_to(folder))]=sha(f)
 assets.update({'classic/'+p.name:sha(p)for p in a.core.iterdir()if p.is_file()})
 for n,h in bound.items():assert sha(ROOT/n)==h,('Candidate sources changed',n)
 compact=lambda d:{k:v for k,v in d.items()if k not in ['rows','images','captures']}
 report={'passed':True,'build':179,'version':'1.9.2','sourceSha256':bound,'sourceUnchangedDuringRun':True,'baseline':compact(b),'candidate':compact(c),'candidateProcess':process,'candidateProcessSha256':sha(a.after/'process.json'),'enhancedLightingProcess':lighting_process,'enhancedLightingProcessSha256':sha(a.after/'lighting-process.json'),'enhancedLighting':lighting,'enhancedLightingLogSha256':sha(a.after/'lighting.log'),'enhancedLightingCaptureSha256':{f.name:sha(f)for f in(a.after/'lighting').glob('*.ppm')},'sampleCount':len(c['rows']),'imageStateCount':len(c['images']),'changedPixelsRestrictedToEffectBounds':True,'completedWarpOverlaysAbsent':True,'classicCapturesExactlyUnchanged':len(classic),'completedBuildingCapturesExactlyUnchanged':36,'postConstructionFixtureHealth':'Construction time is shortened without restoring full health; completed sprites may display normal low-health damage flames, identical before/after. Warp overlay 17 is absent after completion.','cpuGpuMaximumChannelDifference':max(int(r['max_cpu_gpu'])for r in c['rows']),'cpuGpuMaximumMeanDifference':max(float(r['mean_cpu_gpu'])for r in c['rows']),'ownedAssetSha256':assets,'originalInputCheckpointUnchanged':input_checkpoint,'comparisonSheets':sheets,'captureSha256':c['captures'],'baselineCaptureSha256':b['captures'],'limits':['Real production native CPU and GLES renderer on Mesa llvmpipe, not physical Android GPU. Full live captures use 2x HD/Carbot and 1x Classic; no runtime density 1x/4x HD parity claim.','Fixture uses real native warp-order/iscript and spell effect functions; construction time shortened to 8 ticks only to reach render stages.','Owned game graphics are external inputs and are not included in the source package.','Main matrix uses enhanced lighting off; six focused enhanced-lighting cases are recorded separately. Companion shader/mathematics tests cover effect mapping boundaries.']}
 a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:report[k]for k in['passed','sampleCount','imageStateCount','classicCapturesExactlyUnchanged','cpuGpuMaximumChannelDifference']}))
if __name__=='__main__':main()
