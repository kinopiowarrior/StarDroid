#!/usr/bin/env python3
"""Exercise production Java graphics transactions and ZIP64 metadata guards."""
from pathlib import Path
import argparse,hashlib,json,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--java-home',type=Path,required=True);args=p.parse_args()
 names=['app/src/main/java/org/openbw/androidtest/'+n+'.java' for n in ('Hd2SpritePack','RemasteredPack','ZipImportBounds')]
 names+=['tests/RemasteredImport126Test.java','tests/run_remastered_import126.py']
 before={n:sha(ROOT/n) for n in names};out=ROOT/'build-native/remastered-import126';classes=out/'classes';classes.mkdir(parents=True,exist_ok=True)
 log=''
 for command in ([args.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,*[ROOT/n for n in names if n.endswith('.java')]],
                 [args.java_home/'bin/java','-Xmx256m','-cp',classes,'org.openbw.androidtest.RemasteredImport126Test',out/'fixtures']):
  result=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=180)
  log+=result.stdout+result.stderr;(out/'run.log').write_text(log)
  if result.returncode:raise RuntimeError(log[-12000:])
 result=json.loads(next(line[7:] for line in log.splitlines() if line.startswith('RESULT ')))
 assert result['passed'] and before=={n:sha(ROOT/n) for n in names},'Sources changed during verification'
 report={**result,'sourceSha256':before,'testCases':[line[5:] for line in log.splitlines() if line.startswith('PASS ')],
 'scope':'Production Java import transactions with real ZIPs, forced ZIP64 and sparse archive offsets beyond4GiB; cancellation, corruption, path/size bounds, atomic pointer, old-generation preservation and concurrent imports. CASC extraction is a contract stub here and separately tested against the actual installation; Android document-provider lifecycle is not simulated.'}
 path=ROOT/'validation/remastered-import126.json';path.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
