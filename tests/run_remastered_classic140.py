#!/usr/bin/env python3
"""Validate caller-owned CASC classic conversion; no game assets are bundled."""
import argparse,datetime,hashlib,json,subprocess,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
NAMES='ArchiveImports NativeArchive ZipImportBounds ProjectFiles CampaignCatalog CampaignData CinematicCatalog InterfaceData MissionBundle GameContent ContentImportTransaction GameContentImport StoryData MusicData NativeData NativeMapArchive NearbyProtocol Hd2SpritePack RemasteredPack InstallationArchive140 ClassicImages140 ClassicStrings140 ClassicLayouts140 RemasteredClassic140'.split()
def sha(p):
 h=hashlib.sha256()
 with Path(p).open('rb') as stream:
  for b in iter(lambda:stream.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--jdk',required=True,type=Path);p.add_argument('--json-jar',required=True,type=Path);p.add_argument('--generation',required=True,type=Path);p.add_argument('--reference-core',required=True,type=Path);p.add_argument('--output',required=True,type=Path);p.add_argument('--report',required=True,type=Path);a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 if any(out.iterdir()):raise SystemExit('--output must be empty')
 app=ROOT/'app/src/main/java/org/openbw/androidtest';sources=[app/(n+'.java') for n in NAMES]+[ROOT/'tests/RemasteredClassic140Test.java',ROOT/'tests/RemasteredClassic140Integration.java',Path(__file__).resolve()]
 before={str(f.relative_to(ROOT)):sha(f) for f in sources};steps=[]
 def run(label,command):
  started=time.monotonic();r=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=1200);log=out/(str(len(steps))+'.log');log.write_text(r.stdout+r.stderr)
  if r.returncode:raise RuntimeError(label+': '+(r.stdout+r.stderr)[-5000:])
  rows=[json.loads(l[7:]) for l in r.stdout.splitlines() if l.startswith('RESULT ')];steps.append({'name':label,'seconds':round(time.monotonic()-started,3),'logSha256':sha(log),'result':rows[-1] if rows else None});print(label,rows[-1] if rows else 'PASS',flush=True);return rows[-1] if rows else None
 classes=out/'classes';classes.mkdir();run('compile production converter',[a.jdk/'bin/javac','--release','8','-cp',a.json_jar,'-d',classes,*[x for x in sources if x.suffix=='.java']])
 prefix=[a.jdk/'bin/java','-Xmx256m','-ea','-cp',str(classes)+':'+str(a.json_jar.resolve())]
 synthetic=run('safety and partial-install policy',prefix+['org.openbw.androidtest.RemasteredClassic140Test',out/'synthetic'])
 actual=run('complete fresh install and retained working install',prefix+['org.openbw.androidtest.RemasteredClassic140Integration',a.generation.resolve(),out/'actual',ROOT/'app/src/main/assets/missions'])
 core={};
 for name in ['STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq']:
  produced=out/'actual/game/mpq'/name;expected=a.reference_core/name
  core[name]={'bytes':produced.stat().st_size,'sha256':sha(produced),'matchesIndependentConversion':sha(produced)==sha(expected)}
  assert core[name]['matchesIndependentConversion'],name
 assert before=={str(f.relative_to(ROOT)):sha(f) for f in sources},'Production source changed during test'
 report={'passed':True,'build':140,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'scope':'Production deterministic MPQ conversion and safe import of caller-owned actual CASC-derived classic resources, all campaign bundles, separate expansion music, classic interface/story export, native-cache preparation, preservation and rollback. Core/HUD/native rendering and SD WebM playback are covered by separate consumer gates.','synthetic':synthetic,'actual':actual,'core':core,'sourceSha256':before,'steps':steps,'limitations':['Original SMK cinematics are not present in current CASC data and are not synthesized.','Only caller-selected installed language data are consumed; this corpus is enUS.','No physical Android file-picker or multiplayer device session was available for this host test.']}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(a.report)
if __name__=='__main__':main()
