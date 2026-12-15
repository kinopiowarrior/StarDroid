#!/usr/bin/env python3
"""Exercise offline CASC import against a user-owned complete installation.

No Blizzard data are bundled. Run:
 python tests/run_remastered_casc_import144.py /path/to/StarCraft --work /tmp/casc-check
The optional --compare directory contains independently extracted HD2 and metadata.
"""
import argparse, hashlib, json, os, shutil, subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('installation',type=Path);p.add_argument('--work',required=True,type=Path);p.add_argument('--compare',type=Path);p.add_argument('--cxx',default='g++');a=p.parse_args()
source_files=[ROOT/'native/remastered/casc_import.h',ROOT/'native/remastered/casc_import.cpp']
source_before={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in source_files}
source=a.installation.resolve();work=a.work.resolve();work.mkdir(parents=True,exist_ok=True)
if any(work.iterdir()):raise SystemExit('--work must be empty')
v=ROOT/'third_party/casclib';build=json.loads((v/'BUILD.json').read_text());tool=work/'test-import'
cmd=[a.cxx,'-std=c++17','-O2','-I'+str(v/'src')]+['-D'+x for x in build['defines']]+[str(v/x) for x in build['sources']]+[str(ROOT/'native/remastered/casc_import.cpp'),str(ROOT/'tests/remastered_casc_import126.cpp'),'-lz','-o',str(tool)]
subprocess.run(cmd,check=True)
checks=[]
def run(label,src,out,extra=(),expected=1,contains=None,env=None):
 r=subprocess.run([str(tool),str(src),str(out),*extra],capture_output=True,text=True,env=env)
 ok=r.returncode==expected and (contains is None or contains in r.stdout)
 checks.append({'name':label,'passed':ok,'returncode':r.returncode,'output':r.stdout.strip()})
 if not ok:raise RuntimeError((label,r.stdout,r.stderr))
 return r.stdout.strip()
result=run('complete installation',source,work/'generation',expected=0,contains='success=1')
run('missing installation metadata',work/'missing',work/'out-missing',contains='missing .build.info')
run('cancel before open',source,work/'out-cancel-start',('0',),3,'cancelled=1')
run('cancel during copy',source,work/'out-cancel-copy',('1048576',),3,'cancelled=1')
marker=work/'existing';marker.mkdir();(marker/'keep').write_text('unchanged')
run('nonempty output preserved',source,marker,contains='not empty');assert (marker/'keep').read_text()=='unchanged'
link=work/'linked';link.symlink_to(marker);run('symlink output rejected',source,link,contains='not empty')
env=dict(os.environ,STARDROID_TEST_FSYNC_FAIL='1');run('writeback failure rejects commit',source,work/'out-fsync',contains='finish saving',env=env)
location=subprocess.check_output([str(tool),'--locate',str(source),'HD2/anim/main_122.anim'],text=True).strip().split('\t')
segment,offset,size=location[0],int(location[1]),int(location[2]);assert size>1000 and '/' not in segment
corrupt=work/'corrupt-install'
try:
 for f in source.rglob('*'):
  target=corrupt/f.relative_to(source)
  if f.is_dir():target.mkdir(parents=True,exist_ok=True)
  elif f.is_file():
   target.parent.mkdir(parents=True,exist_ok=True)
   if f.name==segment:shutil.copyfile(f,target)
   else:
    try:os.link(f,target)
    except OSError:shutil.copyfile(f,target)
 payload=corrupt/'Data/data'/segment
 with payload.open('r+b') as f:
  f.seek(offset+1000);b=f.read(1);f.seek(-1,1);f.write(bytes([b[0]^128]))
 run('damaged BLTE payload rejected',corrupt,work/'out-corrupt',contains='damaged or incomplete')
 payload.unlink();run('missing data segment rejected',corrupt,work/'out-incomplete',contains='graphics file')
finally:shutil.rmtree(corrupt,ignore_errors=True)
def sha(f):
 h=hashlib.sha256()
 with f.open('rb') as stream:
  for block in iter(lambda:stream.read(1024*1024),b''):h.update(block)
 return h.hexdigest()
comparison=None
if a.compare:
 originals={str(f.relative_to(a.compare)).lower():f for f in a.compare.rglob('*') if f.is_file()};matched=0;missing=[];mismatch=[]
 for f in (work/'generation').rglob('*'):
  if not f.is_file():continue
  name=str(f.relative_to(work/'generation'));key='hd2/anim/'+name if name.startswith('main_') else name
  other=originals.get(key)
  if other is None:missing.append(name)
  elif sha(f)!=sha(other):mismatch.append(name)
  else:matched+=1
 comparison={'matching_outputs':matched,'missing_comparisons':missing,'mismatches':mismatch}
 assert not missing and not mismatch,comparison
generation=work/'generation'
files=[f for f in generation.rglob('*') if f.is_file()]
relative={str(f.relative_to(generation)) for f in files}
required={'rez/flc.json','sd/rez/glumain.ui.json','sd/rez/glurdyp.ui.json','font/blizzard-regular.ttf','font/eurostileext-reg.ttf','font/font16.fnt','font/font16.dds','tileset/foliage.bin'}
required.update('tileset/'+name+'.fol' for name in ['badlands','platform','install','ashworld','jungle','desert','ice','twilight'])
missing=sorted(required-relative)
checks.append({'name':'presentation fonts, layouts and foliage metadata retained','passed':not missing,'missing':missing})
assert not missing,missing
import re
scripts=[f for f in files if str(f.relative_to(generation)).startswith('locales/') and f.name.endswith('_hd.txt')]
references=[]
for script in scripts:
 text=script.read_text(encoding='utf-8-sig')
 for path in re.findall(r'</VIDEO(?:AUTOPROCEED)?\s+([^>]+)>',text):
  references.append(path.replace('\\','/').lower())
missing=sorted(set(references)-relative)
checks.append({'name':'all installed illustrated story pages resolve','passed':bool(scripts) and not missing,'scripts':len(scripts),'uniqueVideos':len(set(references)),'missing':missing})
assert scripts and not missing
unexpected=sorted(n for n in relative if n.startswith(('shaders','webui/')))
checks.append({'name':'research-only shader and web bundles excluded','passed':not unexpected,'unexpected':unexpected})
assert not unexpected
classic_required={'classic/arr/units.dat','classic/scripts/iscript.bin','classic/rez/statres.ui.json','classic/rez/network.json','classic/rez/stat_txt.tbl','classic/glue/campaign/phist.dds','classic/glue/palcs/tfont.pcx','classic/campaign/terran/terran01/staredit/scenario.chk','classic/music/terran4.wav'}
classic_required.update('classic/tileset/'+name+'.vx4ex' for name in ['badlands','platform','install','ashworld','jungle','desert','ice','twilight'])
classic_missing=sorted(classic_required-relative)
movies=sum(n.startswith('classic-webm/') and n.endswith('.webm') for n in relative)
cinematic_names = ['starintr', 'starxintr', 'terran1', 'terran2', 'terran3', 'terran4', 'zerg1', 'zerg2', 'zerg3', 'zerg4', 'protoss1', 'protoss2', 'protoss3', 'protoss4', 'xprotoss', 'xterran', 'xzerg']
for name in cinematic_names:
 assert 'classic-webm/smk/' + name + '.webm' in relative, name
 assert 'hd2/smk/' + name + '.webm' in relative, name
checks.append({'name':'all 17 campaign cinematics retained with SD audio and HD picture','passed':True,'movies':len(cinematic_names)})
checks.append({'name':'original core, modern terrain, localized campaign, menu metadata and classic movies retained','passed':not classic_missing and movies>0,'missing':classic_missing,'classicMovies':movies})
assert not classic_missing and movies>0,classic_missing
assert source_before=={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in source_files},'Native source changed during test'
coverage={'files':len(files),'bytes':sum(f.stat().st_size for f in files),'sprites':sum(n.startswith('main_') for n in relative),'illustratedStoryScripts':len(scripts),'illustratedMovies':len(set(references))}
report={'schema':1,'coverage':coverage,'passed':all(c['passed'] for c in checks),'scope':'Offline CASC import using user-owned installation','checks':checks,'comparison':comparison,'source_sha256':{str(f.relative_to(ROOT)):sha(f) for f in [ROOT/'native/remastered/casc_import.h',ROOT/'native/remastered/casc_import.cpp',ROOT/'tests/remastered_casc_import126.cpp',ROOT/'tests/run_remastered_casc_import144.py',v/'BUILD.json',v/'src/common/Sockets.cpp']},'limits':['Host import tests; physical Android UI and performance require separate validation.']}
(work/'results.json').write_text(json.dumps(report,indent=2)+'\n');(ROOT/'validation/casc-import144.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report,indent=2))
