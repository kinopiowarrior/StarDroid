#!/usr/bin/env python3
"""Checks VX4 and VX4EX previews against actual caller-owned terrain records."""
import argparse,hashlib,json,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['input','output','adapter','java-home','json-jar']:p.add_argument('--'+name,type=Path,required=True)
 a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True);assert not a.output.resolve().is_relative_to(ROOT)
 sources=[SRC/'NativeMapPreview.java',SRC/'NativeTerrain110.java',SRC/'NativeMapInfo.java',SRC/'NativeArt.java',SRC/'MapExpansion116.java',Path(__file__),ROOT/'tests/MapPreview140Harness.java.in']
 hashes={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest()for f in sources};java=a.output/'MapPreview140Harness.java';java.write_text((ROOT/'tests/MapPreview140Harness.java.in').read_text());classes=a.output/'classes';cp=str(a.adapter)+':'+str(a.json_jar)
 subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-cp',cp,'-d',str(classes),*[str(f)for f in sources if f.suffix=='.java'],str(java)],check=True)
 q=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(classes)+':'+cp,'org.openbw.androidtest.MapPreview140Harness',str(a.input),str(a.output/'missing')],text=True,capture_output=True);print(q.stdout);print(q.stderr);q.check_returncode();result=json.loads(next(line[7:]for line in q.stdout.splitlines()if line.startswith('RESULT ')))
 report={'passed':True,'result':result,'testedBuild':140,'sourceSha256':hashes,'assetSha256':{str(f.relative_to(a.input)):hashlib.sha256(f.read_bytes()).hexdigest()for f in (a.input/'tileset').glob('*')if f.suffix in ['.cv5','.vf4','.vx4','.vx4ex','.vr4','.wpe']},'physicalAndroidTested':False}
 assert all(hashlib.sha256((ROOT/n).read_bytes()).hexdigest()==h for n,h in hashes.items()),'Source changed during test'
 (ROOT/'validation/map-preview140.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
