#!/usr/bin/env python3
"""Run the production SAF adapter against a deterministic in-memory provider."""
from pathlib import Path
import argparse,hashlib,json,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--jdk',required=True,type=Path);a=p.parse_args()
app=ROOT/'app/src/main/java/org/openbw/androidtest'
sources=list((ROOT/'tests/remastered_saf126').rglob('*.java'))+[app/n for n in ['RemasteredDocuments.java','RemasteredPack.java','Hd2SpritePack.java','ZipImportBounds.java']]
with tempfile.TemporaryDirectory(prefix='stardroid-saf126-') as tmp:
 w=Path(tmp);classes=w/'classes';classes.mkdir()
 subprocess.run([str(a.jdk/'bin/javac'),'-encoding','UTF-8','-d',str(classes),*[str(s) for s in sources]],check=True)
 result=subprocess.check_output([str(a.jdk/'bin/java'),'-cp',str(classes),'org.openbw.androidtest.RemasteredSaf126Test',str(w/'files')],text=True)
 report=json.loads(result);report['scope']='Production DocumentsContract adapter with deterministic fake provider; no physical Android device'
 report['source_sha256']={str(s.relative_to(ROOT)):hashlib.sha256(s.read_bytes()).hexdigest() for s in sources}
 (ROOT/'validation/remastered-saf126.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
