#!/usr/bin/env python3
"""Reconstruct every prepared native source in isolation and bind the receipt to inputs."""
from pathlib import Path
import argparse,hashlib,json,subprocess,sys,tempfile,shutil
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--report',type=Path,default=ROOT/'validation/eud-memory-patches105.json');a=p.parse_args()
 up=json.loads((ROOT/'UPSTREAM.json').read_text());inputs=[Path(__file__),ROOT/'UPSTREAM.json',ROOT/'CAMPAIGN-BUILD.json',ROOT/up['source_archive']['file'],*[ROOT/'scripts'/n for n in ['prepare_native.py','prepare_presentation.py','prepare_feedback.py']],*sorted((ROOT/'patches').glob('*.patch'))]
 before={str(f.relative_to(ROOT)):sha(f)for f in inputs};mismatches=[];generated={}
 with tempfile.TemporaryDirectory(prefix='eud-prepare105-')as temp:
  work=Path(temp)
  for f in inputs:
   q=work/f.relative_to(ROOT);q.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f,q)
  result=subprocess.run([sys.executable,str(work/'scripts/prepare_native.py')],cwd=work,capture_output=True,text=True)
  if result.returncode:raise RuntimeError(result.stdout+result.stderr)
  for directory in ['native-engine','native/generated']:
   for f in sorted((work/directory).rglob('*')):
    if not f.is_file():continue
    relative=f.relative_to(work);generated[str(relative)]=sha(f)
    if not(ROOT/relative).is_file()or(ROOT/relative).read_bytes()!=f.read_bytes():mismatches.append(str(relative))
 stable=before=={str(f.relative_to(ROOT)):sha(f)for f in inputs};report=dict(build=105,passed=stable and not mismatches,sourceSha256=before,preparedSourceSha256=generated,sourcesUnchangedDuringRun=stable,mismatches=mismatches,scope='Complete pinned archive, preparation transforms and ordered patch stack; isolated reconstruction does not modify the project.')
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=report['passed'],inputs=len(before),preparedFiles=len(generated),mismatches=mismatches)));return not report['passed']
if __name__=='__main__':raise SystemExit(main())
