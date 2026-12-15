#!/usr/bin/env python3
"""Recheck the production SAF importer against the retained fake-provider corpus."""
from pathlib import Path
import argparse,hashlib,json,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--jdk',required=True,type=Path);a=p.parse_args()
 app=ROOT/'app/src/main/java/org/openbw/androidtest'
 sources=sorted((ROOT/'tests/remastered_saf126').rglob('*.java'))+[app/n for n in ('RemasteredDocuments.java','RemasteredPack.java','Hd2SpritePack.java','ZipImportBounds.java')]
 bound={str(s.relative_to(ROOT)):sha(s) for s in sources+[Path(__file__).resolve()]}
 with tempfile.TemporaryDirectory(prefix='stardroid-saf127-') as tmp:
  work=Path(tmp);classes=work/'classes';classes.mkdir()
  subprocess.run([str(a.jdk/'bin/javac'),'-encoding','UTF-8','-d',str(classes),*[str(s) for s in sources]],check=True)
  result=subprocess.check_output([str(a.jdk/'bin/java'),'-cp',str(classes),'org.openbw.androidtest.RemasteredSaf126Test',str(work/'files')],text=True)
  report=json.loads(result)
 if not report.get('passed') or any(sha(ROOT/n)!=digest for n,digest in bound.items()):raise RuntimeError('Provider regressions failed or sources changed')
 report['sourceSha256']=bound
 report['scope']='Current127 DocumentsContract adapter and import transaction classes against22 retained deterministic provider scenarios; real Android providers remain untested.'
 output=ROOT/'validation/remastered-saf127.json';output.write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps({k:v for k,v in report.items() if k!='sourceSha256'},indent=2))
if __name__=='__main__':main()
