#!/usr/bin/env python3
"""Exercise the actual queued UI-to-native diagnostics toggle adapter."""
from pathlib import Path
import argparse,hashlib,json,subprocess
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);a=p.parse_args()
tracked=[JAVA/'NativeSurface.java',JAVA/'Diagnostics159.java',ROOT/'tests/DiagnosticsHooks159Harness.java.in',Path(__file__).resolve(),ROOT/'tests/run_lobby_ui94.py'];before={str(f.relative_to(ROOT)):sha(f)for f in tracked}
out=ROOT/'build-native/diagnostics-hooks159';out.mkdir(parents=True,exist_ok=True)
source=out/'DiagnosticsHooks159Harness.java';source.write_text((ROOT/'tests/DiagnosticsHooks159Harness.java.in').read_text().replace('/* PRODUCTION_METHOD */',method((JAVA/'NativeSurface.java').read_text(),'setDiagnostics159')))
classes=out/'classes';classes.mkdir(exist_ok=True)
subprocess.run([a.java_home/'bin/javac','--release','8','-encoding','UTF-8','-d',classes,JAVA/'Diagnostics159.java',source],check=True)
r=subprocess.run([a.java_home/'bin/java','-cp',classes,'org.openbw.androidtest.DiagnosticsHooks159Harness'],capture_output=True,text=True);(out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr);r.check_returncode()
summary=json.loads(next(s[7:]for s in r.stdout.splitlines()if s.startswith('RESULT ')))
assert before=={str(f.relative_to(ROOT)):sha(f)for f in tracked},'Source changed during hook test'
(ROOT/'validation/diagnostics-hooks159.json').write_text(json.dumps({'passed':summary['passed'],'build':159,'result':summary,'sourceSha256':before,'scope':'Extracted production NativeSurface.setDiagnostics159 with actual Java Diagnostics159 and deterministic queued JNI adapter. Rapid OFF/ON preserves FIFO native recording generations and final stopped report; no UI-thread JNI.','limits':['Host adapter, not physical Android scheduling.']},indent=2)+'\n')
