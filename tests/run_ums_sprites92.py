#!/usr/bin/env python3
"""Exercise THG2 sentinels and owner rejection in the real map loader."""
from pathlib import Path
import argparse, hashlib, json, os, struct, subprocess
from create_ums_fixtures89 import scenario, chunk, mpq

ROOT=Path(__file__).resolve().parents[1]

def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--data',type=Path,required=True)
 p.add_argument('--engine-dir',type=Path,default=ROOT/'native-engine')
 p.add_argument('--baseline-exe',type=Path)
 p.add_argument('--corpus-dir',type=Path)
 p.add_argument('--output',type=Path,default=ROOT/'validation/ums-sprites92.json')
 a=p.parse_args();stage=a.engine_dir.resolve();out=ROOT/'build-native/ums-sprites92';out.mkdir(parents=True,exist_ok=True)
 sources=[Path(__file__).resolve(),ROOT/'tests/native_ums_sprites92.cpp',ROOT/'tests/native_ums_integration89.cpp',
          ROOT/'tests/create_ums_fixtures89.py',ROOT/'patches/native-ums-sprites92.patch',
          *sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),
          *sorted(stage.rglob('*.h'))]
 before={str(x):sha(x) for x in sources}
 smacker=out/'smacker.o';exe=out/'sprites';corpus=out/'corpus'
 subprocess.run(['gcc','-O0','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],check=True)
 flags=['-std=c++17','-O0','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
        *['-I'+str(x) for x in (stage,stage/'ui',stage/'web')]]
 for source,target in [('native_ums_sprites92.cpp',exe),('native_ums_integration89.cpp',corpus)]:
  subprocess.run([os.environ.get('CXX','g++'),*flags,str(ROOT/'tests'/source),str(ROOT/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(target)],check=True)
 def run(command,log):
  for binary in [exe,corpus,a.baseline_exe]:
   if binary and binary.exists():binary.chmod(binary.stat().st_mode|0o111)
  r=subprocess.run(list(map(str,command)),capture_output=True,text=True,errors='replace',timeout=90)
  log.write_text(r.stdout+r.stderr);return r
 def record(typ=0,x=640,y=640,owner=0,flags=0):return struct.pack('<HHHBBH',typ,x,y,owner,0,flags)
 cases=[('all-ff',b'\xff'*10,'none',1),
        ('off-map-unit-owner255',record(x=65535,y=65535,owner=255),'none',1),
        ('off-map-sprite-owner255',record(130,x=65535,y=65535,owner=255,flags=0x1000),'none',1),
        ('sprite-none-owner255',record(65535,owner=255,flags=0x1000),'none',1),
        ('valid-unit-owner255',record(owner=255),'THG2: invalid owner 255',1),
        ('valid-sprite-owner255',record(130,owner=255,flags=0x1000),'THG2: invalid owner 255',1),
        ('valid-unit-owner12',record(owner=12),'THG2: invalid owner 12',1),
        ('valid-unit',record(),'none',2),
        ('valid-sprite',record(130,owner=11,flags=0x1000),'none',1),
        ('mixed-records',b'\xff'*10+record()+b'\xff'*10,'none',2),
        ('partial-record',b'\xff'*9,'Invalid THG2 record size',1)]
 results=[]
 original=scenario('settings')
 for name,records,error,marines in cases:
  pos=0;parts=[]
  while pos<len(original):
   tag=original[pos:pos+4].decode('ascii');n=struct.unpack_from('<I',original,pos+4)[0]
   data=original[pos+8:pos+8+n];parts.append(chunk(tag,records if tag=='THG2' else data));pos+=8+n
  path=out/(name+'.scx');path.write_bytes(mpq(b''.join(parts)));digest=sha(path)
  r=run([exe,a.data,path,error,marines],out/(name+'.log'))
  item={'case':name,'passed':r.returncode==0,'archiveSha256':digest,'originalBytesUnchanged':sha(path)==digest}
  if a.baseline_exe and error=='none' and name not in ('valid-unit','valid-sprite'):
   old=run([a.baseline_exe,a.data,'corpus',path,12],out/(name+'-baseline.log'))
   item['baselineRejected']=old.returncode!=0 and 'THG2: invalid owner' in old.stdout+old.stderr
  results.append(item)
 real=[]
 if a.corpus_dir:
  maps=json.loads((ROOT/'tests/ums_corpus92_sources.json').read_text())['maps']
  for item in maps:
   if item['id'] not in ('Y34x9qjc','zhDrgBd7'):continue
   path=a.corpus_dir.resolve()/'maps'/item['filename'];digest=sha(path)
   r=run([corpus,a.data,'corpus',path,1800],out/(item['id']+'.log'))
   text=r.stdout+r.stderr
   expected='THG2: invalid owner 12' if item['id']=='zhDrgBd7' else None
   real.append({'id':item['id'],'sourceUrl':item['sourceUrl'],'sha256':digest,
                'originalBytesUnchanged':sha(path)==digest,'exitCode':r.returncode,
                'expectedRejectionRetained':bool(expected and expected in text),
                'runtimePassed':r.returncode==0,'output':text[-5000:]})
 report={'passed':all(x['passed'] and x['originalBytesUnchanged'] and x.get('baselineRejected',True) for x in results),
         'checks':results,'realMaps':real,'sourceSha256':before,
         'sourceUnchangedDuringRun':all(sha(x)==before[str(x)] for x in sources),
         'binarySha256':{str(x):sha(x) for x in (exe,corpus)},
         'scope':'Actual map loader, rendering, owner rejection, bounded 1800-frame community smoke test; not a playthrough.'}
 report['passed'] &= report['sourceUnchangedDuringRun']
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps({'passed':report['passed'],'checks':len(results),'realMaps':[{k:v for k,v in x.items() if k!='output'} for x in real]}))
 return 0 if report['passed'] else 1

if __name__=='__main__':raise SystemExit(main())
