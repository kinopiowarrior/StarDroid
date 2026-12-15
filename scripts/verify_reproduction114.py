#!/usr/bin/env python3
"""Rebuild prepared sources in an isolated tree and compare every byte."""
from pathlib import Path
import datetime,hashlib,json,shutil,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def inventory(directory):return {p.relative_to(directory).as_posix():sha(p) for p in sorted(directory.rglob('*')) if p.is_file()}
def main():
 upstream=json.loads((ROOT/'UPSTREAM.json').read_text())
 paths=[ROOT/n for n in ('UPSTREAM.json','CAMPAIGN-BUILD.json','scripts/prepare_native.py','scripts/prepare_presentation.py','scripts/prepare_feedback.py','scripts/verify_reproduction114.py',upstream['source_archive']['file'])]
 paths+=sorted((ROOT/'patches').glob('*.patch'))
 before={p.relative_to(ROOT).as_posix():sha(p) for p in paths}
 current=inventory(ROOT/'native-engine');generated={str(p.relative_to(ROOT)):sha(p) for p in sorted((ROOT/'native/generated').glob('*.cpp'))}
 log=ROOT/'validation/source-reproduction114.log'
 with tempfile.TemporaryDirectory(prefix='stardroid-reproduction114-') as temporary:
  stage=Path(temporary)
  for name in before:
   destination=stage/name;destination.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(ROOT/name,destination)
  result=subprocess.run(['python3',str(stage/'scripts/prepare_native.py')],cwd=stage,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
  log.write_text(result.stdout)
  if result.returncode:raise RuntimeError('Isolated preparation failed; see '+str(log))
  rebuilt=inventory(stage/'native-engine');wrappers={str(p.relative_to(stage)):sha(p) for p in sorted((stage/'native/generated').glob('*.cpp'))}
  if rebuilt!=current:raise RuntimeError('Prepared source mismatch: '+str(sorted(n for n in set(rebuilt)|set(current) if rebuilt.get(n)!=current.get(n))))
  if wrappers!=generated:raise RuntimeError('Generated wrapper mismatch')
 stable=all(sha(ROOT/n)==h for n,h in before.items()) and inventory(ROOT/'native-engine')==current and all(sha(ROOT/n)==h for n,h in generated.items())
 if not stable:raise RuntimeError('Sources changed during reproduction')
 report={'build':114,'passed':True,'preparedEngineSources':current,'patches':{n:h for n,h in before.items() if n.startswith('patches/')},'prepareScriptSha256':before['scripts/prepare_native.py'],'generatedSources':generated,'preparationInputSha256':before,'sourcesUnchangedDuringReproduction':stable,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'logSha256':sha(log),'method':'Pinned upstream archive plus ordered patch stack regenerated in a new isolated temporary project; all prepared engine files and generated native wrappers compared byte-for-byte to frozen production without modifying the production tree.'}
 (ROOT/'validation/source-reproduction114.json').write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps({'passed':True,'preparedEngineFiles':len(current),'generatedWrappers':len(generated),'patches':len(report['patches'])}))
if __name__=='__main__':main()
