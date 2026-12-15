#!/usr/bin/env python3
"""Verify the real modern-SPK import failure against private original mission assets."""
from pathlib import Path
import argparse,hashlib,json,os,shlex,struct,subprocess,sys,time
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
sys.path.insert(0,str(ROOT/'scripts'))
from rebuild_mission_mpq import cipher,hash_name

def sha(p):
 h=hashlib.sha256()
 with p.open('rb')as f:
  for b in iter(lambda:f.read(4*1024*1024),b''):h.update(b)
 return h.hexdigest()
def mpq(data):
 hashes=bytearray(b'\xff'*32);slot=hash_name('parallax/star.spk',0)&1
 struct.pack_into('<IIHHI',hashes,slot*16,hash_name('parallax/star.spk',1),hash_name('parallax/star.spk',2),0,0,0)
 block=struct.pack('<IIII',32,len(data),len(data),0x81000000);ht=32+len(data);bt=ht+32
 return struct.pack('<4sIIHHIIII',b'MPQ\x1a',32,bt+16,0,3,ht,bt,2,1)+data+cipher(hashes,hash_name('(hash table)',3),True)+cipher(block,hash_name('(block table)',3),True)
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for key in ('data','modern-spk','indexed-spk'):p.add_argument('--'+key,type=Path,required=True)
 p.add_argument('--java-home',type=Path,default=ROOT/'.tools/jdk-17.0.21+9');p.add_argument('--include',type=Path,default=ROOT/'build-native/lighting151/include');p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/test-deps/json.jar');p.add_argument('--report',type=Path,default=ROOT/'validation/stars158.json');a=p.parse_args();out=ROOT/'build-native/stars158/check';out.mkdir(parents=True,exist_ok=True);fixture=out/'private';fixture.mkdir(exist_ok=True)
 assert sha(a.modern_spk)=='25117834b6ffb6751eb15fd1cc18bfdb3a958a103414d8d82f0d7e2872f192cb','Must reproduce the exact earlier imported modern input'
 assert sha(a.indexed_spk)=='d2b6a3a3cd01fd6b5b40ab8fef0e64fa75bc280fd6ca7763566898df731fe0de','Expected independently verified indexed SD artwork'
 (fixture/'wrong-modern.mpq').write_bytes(mpq(a.modern_spk.read_bytes()));(fixture/'correct-modern.mpq').write_bytes(mpq(a.indexed_spk.read_bytes()))
 flags=['-std=c++17','-O0','-g0','-pthread','-DUSE_OZONE','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-I'+str(a.include.resolve()),*['-I'+str(ROOT/'native-engine'/s)for s in ('','ui','web')]]
 units=[ROOT/'tests/native_stars158.cpp',ROOT/'native/generated/wasm_backend.cpp',ROOT/'native/gpu_renderer.cpp'];cxx=os.environ.get('CXX','g++')
 java=[SRC/(n+'.java')for n in ('RemasteredPack','CarbotPack141','Hd2SpritePack','ZipImportBounds','ArchiveImports','NativeArchive')]
 deps={Path(__file__).resolve(),*java,ROOT/'tests/StarsImport158Test.java',ROOT/'tests/stars_import158.cpp',ROOT/'native/remastered/casc_import.cpp',ROOT/'native/remastered/casc_import.h',ROOT/'patches/native-stars158.patch',ROOT/'scripts/prepare_native.py',ROOT/'vendor/libsmacker/smacker.c',ROOT/'scripts/rebuild_mission_mpq.py'}
 raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',*map(str,units)],text=True,cwd=ROOT)
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):deps.add((ROOT/name).resolve())
 def binding():return {str(f.relative_to(ROOT)):sha(f)for f in sorted(deps)if f.is_relative_to(ROOT)}
 input_files={'modernSPK':a.modern_spk,'indexedSDSPK':a.indexed_spk,**{name:a.data/name for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq','BroodWar.mpq')}};inputs={k:sha(v)for k,v in input_files.items()};before=binding();start=time.monotonic()
 subprocess.run(['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],check=True)
 with (out/'compile.log').open('w')as log:subprocess.run([cxx,*flags,*units,out/'smacker.o','-l:libGL.so.1','-l:libEGL.so.1','-o',out/'stars158'],stdout=log,stderr=subprocess.STDOUT,check=True,cwd=ROOT)
 r=subprocess.run([out/'stars158',a.data.resolve(),fixture.resolve(),a.indexed_spk.resolve(),fixture.resolve()],text=True,capture_output=True,cwd=ROOT,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),timeout=240);(out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr,flush=True);r.check_returncode();result=json.loads(next(x[7:]for x in r.stdout.splitlines()if x.startswith('RESULT ')));assert result['passed'] and result['visibleCases']==21 and result['negativeControls']==3
 imports=out/'stars-import158';subprocess.run([cxx,'-std=c++17','-O0','-ffunction-sections','-fdata-sections','-I'+str(ROOT/'third_party/casclib/src'),ROOT/'tests/stars_import158.cpp','-Wl,--gc-sections','-o',imports],check=True);subprocess.run([imports],check=True)
 stub=out/'RemasteredLocales149.java';stub.write_text('package org.openbw.androidtest; final class RemasteredLocales149 { static boolean localizedAsset(String n){ return false; } }\n')
 subprocess.run([a.java_home/'bin/javac','--release','8','-cp',a.json_jar,'-d',out/'classes',*java,stub,ROOT/'tests/StarsImport158Test.java'],check=True);subprocess.run([a.java_home/'bin/java','-cp',str(out/'classes')+':'+str(a.json_jar),'org.openbw.androidtest.StarsImport158Test'],check=True)
 assert before==binding(),'Sources changed during verification'
 assert inputs=={k:sha(v)for k,v in input_files.items()},'Private input assets changed during verification'
 report={'passed':True,'testedBuild':158,'result':result,'modernResourceProvenance':{'product':'StarCraft1','build':'1.23.10.13515','buildConfig':'864772b9ff94f6d372aa4ee90ee2f8ab','rootContentMD5':'b96213f265684e16db5a8552eba1be09','retainedWrongPath':'parallax/star.spk','correctIndexedPath':'SD/TileSet/platform.spk','source':'https://level3.ssl.blizzard.com/tpr/sc1live/config/86/47/864772b9ff94f6d372aa4ee90ee2f8ab','verification':'Individual archived payload byte ranges; BLTE chunk MD5, decoded content MD5, then SHA256 matched exact earlier converted-core140 input.'},'capturesSha256':{p.name:sha(p)for p in fixture.glob('*.ppm')},'sourceSha256':before,'privateInputSha256':inputs,'executableSha256':sha(out/'stars158'),'seconds':time.monotonic()-start,'scope':'Actual full native campaign305 startup through original MPQ loader; exact modern imported HD-atlas SPK negative control reproduces absent Classic stars. Original SD payload recovered from official indexed resource. Existing-core fallback from prepared graphics pack, in-game HD/SD switch, Carbot prepared view, scene reload and new-core lookup verified. Real Braxis terrain/palette/sprites/fog, original start viewport and revealed view, 100% and50% zoom; full CPU/GLES frames byte-identical and simulation hashes unchanged. Exact production import namespace/rank and Java archive/Carbot shared-view classification execute.','limits':['One graphics reimport is necessary for existing converted-only installs because older imports discarded SD/TileSet/platform.spk and released the source URI. No core MPQs are replaced.','Classic fog semantics are preserved; no claim that original unexplored-fog visibility was independently validated.','Prepared graphics catalog for switch tests is minimal/synthetic; Classic mission and SPK artwork are original.','Mesa GLES correctness only; no physical Android or phone performance claim.','Java locale classifier is stubbed false; tested exact SD asset path does not enter locale routing. No Blizzard artwork is distributed.']}
 a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
