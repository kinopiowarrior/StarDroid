#!/usr/bin/env python3
"""Initialize and render all three native HUDs using only newly converted CASC core MPQs."""
from pathlib import Path
import argparse,hashlib,json,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
def sha(p):
 h=hashlib.sha256()
 with p.open('rb')as f:
  for b in iter(lambda:f.read(4*1024*1024),b''):h.update(b)
 return h.hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ['core','generation','java-home','json-jar','output','extractor']:p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/fresh-classic-hud140.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 core={n:a.core/n for n in ['STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq']};archive_hashes={n:sha(f)for n,f in core.items()};aliases=out/'core-input';aliases.mkdir(exist_ok=True)
 for target,name in [('StarDat.mpq','STARDAT.MPQ'),('BrooDat.mpq','BROODAT.MPQ'),('patch_rt.mpq','patch_rt.mpq')]:
  f=aliases/target
  if f.is_symlink():f.unlink()
  assert not f.exists();f.symlink_to(core[name].resolve())
 targets={'game/'+r+n+'.pcx'for r in 'ztp'for n in ['console','conover','pbrempt','pbrfull']}
 targets|={'unit/cmdbtns/ticon.pcx','game/tfontgam.pcx','unit/cmdbtns/cmdicons.grp','arr/portdata.dat','arr/portdata.tbl','game/icons.grp','font/font.gid','rez/stat_txt.tbl','rez/statdata.bin','rez/statres.bin','tileset/badlands.wpe','cursor/arrow.grp'}
 targets|={'unit/wirefram/'+n+'.grp'for n in ['wirefram','grpwire','tranwire']}
 targets|={'unit/cmdbtns/'+r+'cmdbtns.grp'for r in 'ztp'}|{'dlgs/'+r+'.grp'for r in ['zerg','terran','protoss']}|{'rez/statbtn'+r+'.bin'for r in 'ztp'}
 targets|={prefix+'font'+size+'.fnt'for prefix in ['font/','files/font/']for size in ['8','10','12','14','16','16x','32','50']}
 for slot,archive in enumerate(core.values()):
  for name in sorted(targets):
   dest=out/'classic'/str(slot)/name;dest.parent.mkdir(parents=True,exist_ok=True)
   r=subprocess.run([str(a.extractor),str(archive),name,str(dest)],capture_output=True)
   if r.returncode:dest.unlink(missing_ok=True)
 # No legacy archive path or extraction fallback is supplied to this run.
 cmd=[sys.executable,str(ROOT/'tests/run_hud_visual140.py'),'--harness',str(ROOT/'tests/FreshClassicHud140Harness.java.in'),'--tested-build','140','--respect-paint-antialias','--reuse-assets','--classic-data',str(aliases),'--report',str(a.report)]
 for n in ['generation','java-home','json-jar','output','extractor']:cmd+=['--'+n,str(getattr(a,n.replace('-','_')))]
 subprocess.run(cmd,check=True);assert archive_hashes=={n:sha(f)for n,f in core.items()}
 d=json.loads(a.report.read_text());d['sourceSha256'][str(Path(__file__).relative_to(ROOT))]=sha(Path(__file__));d['freshCoreArchiveSha256']=archive_hashes
 d['scope']='Fresh CASC-converted core MPQs only, no legacy archive/extracted asset fallback. Actual NativeHud/NativeArt constructors and rendering for Zerg/Terran/Protoss in Classic and Remastered; mandatory statres/statdata/statbtn layouts, consoles, palettes, fonts, cursor and command assets. Real HD art, selection cursor and cargo hit coverage. Native gameplay values/wire colors and video decoding use host adapters; no phone or movie-timing claim.'
 a.report.write_text(json.dumps(d,indent=2)+'\n')
if __name__=='__main__':main()
