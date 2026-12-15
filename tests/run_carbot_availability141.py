#!/usr/bin/env python3
"""Independent real-class capability, archive namespace and malformed-manifest gate."""
from pathlib import Path
import argparse,hashlib,json,subprocess
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for key in ['java-home','json-jar','output']:p.add_argument('--'+key,type=Path,required=True)
 p.add_argument('--report',type=Path,default=ROOT/'validation/carbot-availability141.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 files=[SRC/(n+'.java') for n in ['Hd2SpritePack','CarbotPack141','RemasteredPack','ZipImportBounds','ArchiveImports','NativeArchive']]+[ROOT/'tests/CarbotAvailability141Test.java',Path(__file__)]
 before={str(f.relative_to(ROOT)):sha(f) for f in files};java=files[:-1]
 for command in [[a.java_home/'bin/javac','--release','8','-cp',a.json_jar,'-d',out/'classes',*java],[a.java_home/'bin/java','-cp',str(out/'classes')+':'+str(a.json_jar),'org.openbw.androidtest.CarbotAvailability141Test',out/'fixtures']]:
  r=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=120);assert r.returncode==0,r.stdout+r.stderr
 result=json.loads(next(x[7:] for x in r.stdout.splitlines() if x.startswith('RESULT ')));assert before=={str(f.relative_to(ROOT)):sha(f) for f in files},'Source changed during gate'
 a.report.write_text(json.dumps({'passed':True,'result':result,'sourceSha256':before,'externalJsonJarSha256':sha(a.json_jar),'scope':'Full production Hd2SpritePack,CarbotPack141,RemasteredPack,ZipImportBounds,ArchiveImports and NativeArchive Java classes compile and execute with actual JSON parser. Capability checks cover attestation plus critical assets, missing/empty files, symlink marker/generation/ancestors, unavailable optional data, malformed JSON/skin IDs/image IDs, archive traversal and simulation namespace rejection. Dummy critical files test readiness boundaries only; actual native sprites and presentation payloads have separate real-asset checks.'},indent=2)+'\n');print(r.stdout.strip())
if __name__=='__main__':main()
