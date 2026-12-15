#!/usr/bin/env python3
"""Convert caller-owned retail JSON and validate it through the production BIN decoder."""
import argparse,hashlib,json,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['input','output','legacy','adapter','java-home','json-jar']:p.add_argument('--'+name,type=Path,required=True)
 a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
 assert not a.output.resolve().is_relative_to(ROOT),'Keep caller assets outside source'
 tracked=[SRC/'ClassicLayouts140.java',SRC/'NativeArt.java',SRC/'NativeScenarioText.java',SRC/'GameLanguage.java',SRC/'MenuLabels.java',Path(__file__),ROOT/'tests/ClassicLayouts140Harness.java.in']
 hashes={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest()for f in tracked}
 template=ROOT/'tests/ClassicLayouts140Harness.java.in';java=a.output/'ClassicLayouts140Harness.java';java.write_text(template.read_text())
 classes=a.output/'classes';classpath=str(a.adapter)+':'+str(a.json_jar)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-cp',classpath,'-d',str(classes),*[str(f)for f in tracked if f.suffix=='.java'],str(java)],check=True)
 q=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(classes)+':'+classpath,'org.openbw.androidtest.ClassicLayouts140Harness',str(a.input),str(a.output/'rez'),str(a.legacy)],text=True,capture_output=True)
 print(q.stdout);print(q.stderr);q.check_returncode();result=json.loads(next(line[7:]for line in q.stdout.splitlines()if line.startswith('RESULT ')))
 report={'passed':result['passed'],'result':result,'testedBuild':140,'sourceSha256':hashes,'inputs':{f.name:hashlib.sha256(f.read_bytes()).hexdigest()for f in a.input.glob('*.json')},'physicalAndroidTested':False,'limits':['Actual retail JSON, RC3 labels, production converter and NativeArt.Dialog decoder. Movie decoding and converted PCX visual rendering are validated by the import/runtime suites.']}
 assert all(hashlib.sha256((ROOT/n).read_bytes()).hexdigest()==h for n,h in hashes.items()),'Sources changed during test'
 (ROOT/'validation/classic-layouts140.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
