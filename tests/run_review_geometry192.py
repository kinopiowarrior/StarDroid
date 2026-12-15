#!/usr/bin/env python3
"""Independent property probe against the production gutter geometry helper."""
from pathlib import Path
import hashlib,json,subprocess

ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'app/src/main/java/org/openbw/androidtest/SideControls192.java'
TEST=ROOT/'tests/ReviewGeometry192.java'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    out=ROOT/'build-native/review-geometry192';out.mkdir(parents=True,exist_ok=True)
    stub=out/'android/graphics/RectF.java';stub.parent.mkdir(parents=True,exist_ok=True)
    stub.write_text('package android.graphics;public final class RectF{public float left,top,right,bottom;public RectF(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}}')
    before={str(p.relative_to(ROOT)):sha(p) for p in (SOURCE,TEST,Path(__file__))}
    java=ROOT/'.tools/jdk-17.0.21+9/bin'
    subprocess.run([str(java/'javac'),'--release','8','-d',str(out/'classes'),str(stub),str(SOURCE),str(TEST)],check=True)
    run=subprocess.run([str(java/'java'),'-ea','-cp',str(out/'classes'),'org.openbw.androidtest.ReviewGeometry192'],text=True,capture_output=True,check=True)
    result=json.loads(run.stdout);print(run.stdout,end='')
    assert before=={name:sha(ROOT/name) for name in before},'Sources changed during run'
    report={'passed':True,'sourceSha256':before,'result':result,'limits':['Production layout helper executes in a JVM. RectF is a field-only adapter. This checks fit, separation and transform invariants; it is not a physical Android touch-dispatch test.']}
    (ROOT/'validation/review-geometry192.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
