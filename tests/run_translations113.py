#!/usr/bin/env python3
from pathlib import Path
import argparse,hashlib,json,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--java-home',type=Path,required=True);a=p.parse_args();out=ROOT/'build-native/translations113';out.mkdir(parents=True,exist_ok=True)
 files=[ROOT/n for n in ('app/src/main/assets/native/ui-languages.tsv','app/src/main/java/org/openbw/androidtest/PortText.java','tests/translations113.json','tests/Translations113Test.java','tests/run_translations113.py')];before={str(f.relative_to(ROOT)):sha(f)for f in files};keys=json.loads(files[2].read_text());(out/'keys.txt').write_text('\n'.join(keys)+'\n')
 rows={}
 for line in files[0].read_text().splitlines():
  if not line or line.startswith('#'):continue
  cells=line.split('\t');assert len(cells)==5
  rows[cells[0]]=cells
 for key in keys:assert key in rows and all(rows[key]),key
 steps=[]
 for cmd in ([a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',out/'classes',files[1],files[3]],[a.java_home/'bin/java','-cp',out/'classes','org.openbw.androidtest.Translations113Test',files[0],out/'keys.txt']):
  r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True);print(r.stdout+r.stderr);steps.append(dict(exitCode=r.returncode,output=r.stdout+r.stderr));assert r.returncode==0
 stable=all(sha(ROOT/k)==v for k,v in before.items());(ROOT/'validation/translations113.json').write_text(json.dumps(dict(build=113,passed=stable,sourceSha256=before,sourcesUnchangedDuringRun=stable,keys=len(keys),steps=steps),ensure_ascii=False,indent=2)+'\n')
if __name__=='__main__':main()
