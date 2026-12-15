#!/usr/bin/env python3
"""Exercise production map import against pinned external UMS map archives."""
from pathlib import Path
import argparse, hashlib, json, os, subprocess

ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--corpus-dir',type=Path,default=ROOT/'build-native/ums90-maps')
p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/json-20240303.jar')
args=p.parse_args()
out=ROOT/'build-native/ums-corpus90-java';out.mkdir(exist_ok=True)
def java_tool(name):
    home=os.environ.get('JAVA_HOME')
    candidate=Path(home)/'bin'/name if home else None
    return str(candidate) if candidate and candidate.exists() else name
source=ROOT/'app/src/main/java/org/openbw/androidtest'
inputs=[source/(name+'.java') for name in ('NativeMapInfo','NativeMapCheck','NativeMaps')]
inputs += [ROOT/'tests/UmsCorpus90Test.java', ROOT/'tests/ums_corpus90_sources.json',Path(__file__)]
def hashes():
    return {str(x.relative_to(ROOT)):hashlib.sha256(x.read_bytes()).hexdigest() for x in inputs}
before=hashes()
subprocess.run([java_tool('javac'),'-encoding','UTF-8','-cp',str(args.json_jar),'-d',str(out),
                *map(str,inputs[:4])],check=True)
result=subprocess.run([java_tool('java'),'-Xmx128m','-Dfile.encoding=UTF-8','-cp',os.pathsep.join(map(str,[out,args.json_jar])),
                       'org.openbw.androidtest.UmsCorpus90Test',str(args.corpus_dir),str(inputs[4])],
                      capture_output=True,text=True,check=True)
report=json.loads(result.stdout)
report['scope']='Production Java metadata, unchanged archive import, reimport deduplication and cleanup. No Android device or map playthrough.'
report['sourceSha256']=before
assert before==hashes(),'Source changed during test; rerun'
(ROOT/'validation/ums-corpus-import90.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
print(json.dumps({'passed':report['passed'],'checks':report['checks'],'maps':report['mapCount']}))
