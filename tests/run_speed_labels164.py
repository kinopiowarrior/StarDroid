#!/usr/bin/env python3
"""Execute actual locale lookup and speed callbacks on the host JVM."""
from pathlib import Path
import hashlib,json,subprocess
from run_lobby_ui94 import method
R=Path(__file__).resolve().parents[1]
S=R/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    compile_report=json.loads((R/'validation/java-ui164.json').read_text())
    assert compile_report['passed']
    for name,digest in compile_report['sourceSha256'].items():assert sha(R/name)==digest,'Stale production Java classes'
    tracked=[S/'GameLocales149.java',S/'PortText.java',S/'NativeSurface.java',R/'app/src/main/assets/native/ui-languages.tsv',Path(__file__),R/'tests/SpeedLabels164Test.java.in',R/'tests/run_lobby_ui94.py']
    before={str(p.relative_to(R)):sha(p) for p in tracked}
    out=R/'build-native/speed-labels164';out.mkdir(parents=True,exist_ok=True)
    source=out/'SpeedLabels164Test.java'
    source.write_text((R/'tests/SpeedLabels164Test.java.in').read_text().replace('@SPEED_METHOD@',method((S/'NativeSurface.java').read_text(),'drawSpeedOptions136')))
    jdk=R/'.tools/jdk-17.0.21+9/bin'
    cp=':'.join(map(str,[R/'build-native/replay-java164/classes',R/'.tools/android-35/android.jar',R/'build-native/test-deps/json.jar']))
    subprocess.run([jdk/'javac','--release','8','-cp',cp,'-d',out,source],check=True)
    run=subprocess.run([jdk/'java','-ea','-cp',str(out)+':'+cp,'org.openbw.androidtest.SpeedLabels164Test',R/'app/src/main/assets/native/ui-languages.tsv'],capture_output=True,text=True)
    (out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr,end='');run.check_returncode()
    result=json.loads(next(line[7:] for line in run.stdout.splitlines() if line.startswith('RESULT ')))
    assert before=={str(p.relative_to(R)):sha(p) for p in tracked}
    report={**result,'build':164,'sourceSha256':before,'productionCompileReportSha256':sha(R/'validation/java-ui164.json'),'physicalDeviceTested':False,'scope':'Actual GameLocales149/PortText classes with imported-caption fixtures; extracted actual speed menu method executes all eleven callbacks on a minimal radio adapter. No Android rendering claimed.'}
    (R/'validation/speed-labels164.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
