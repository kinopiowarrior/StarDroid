#!/usr/bin/env python3
"""Run the host setup controls and both encrypted guest-admission paths on the host JVM."""
import os, re, shutil, subprocess, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def method(s,name):
    m=re.search(r'^  (?:private |static |public |protected )*\w+ '+name+r'\([^\n]*?\)\s*\{',s,re.M)
    if not m:raise RuntimeError('Missing '+name)
    i=m.end();depth=1
    while depth:
        depth+=int(s[i]=='{')-int(s[i]=='}');i+=1
    return s[m.start():i]

def run():
    jdk=ROOT/'.tools/jdk-17.0.21+9/bin';javac=jdk/'javac' if (jdk/'javac').exists() else shutil.which('javac')
    java=str(Path(javac).with_name('java'));surface=(SRC/'NativeSurface.java').read_text();nearby=(SRC/'NativeNearby.java').read_text()
    with tempfile.TemporaryDirectory(prefix='room-ui-199-') as tmp:
        out=Path(tmp);names=['RoomProtocol','NearbyProtocol','LocalTransport','RoomWire198','LanRoom198','LocalPermissions']
        subprocess.run([javac,'--release','8','-encoding','UTF-8','-d',out,*[SRC/(n+'.java') for n in names],ROOT/'tests/RoomPassword199Test.java'],check=True)
        subprocess.run([java,'-cp',out,'org.openbw.androidtest.RoomPassword199Test'],check=True)
        # Compile the actual game UI callbacks with deterministic dialog/canvas substitutes.
        code=(ROOT/'tests/HostRoomUi199Test.java.in').read_text()
        for name in ['hostPasswordScreen199','roomField198','drawHostPassword199']:
            extracted=method(surface,name).replace('android.widget.EditText','EditText').replace('android.text.InputType.','InputType.').replace('android.text.InputFilter','InputFilter').replace('android.app.AlertDialog','AlertDialog')
            code=code.replace('/* '+name+' */',extracted)
        prompt=method(nearby,'requestPassword199').replace('android.widget.EditText','EditText').replace('android.text.InputType.','InputType.').replace('android.text.InputFilter','InputFilter')
        code=code.replace('/* requestPassword199 */',prompt).replace('/* guestJoinReady199 */',method(nearby,'guestJoinReady199'))
        file=out/'HostRoomUi199Test.java';file.write_text(code)
        subprocess.run([javac,'--release','8','-encoding','UTF-8','-cp',out,'-d',out,file],check=True)
        subprocess.run([java,'-cp',out,'org.openbw.androidtest.HostRoomUi199Test'],check=True)
    join=method(nearby,'join199');discover=method(surface,'drawNearby');custom=method(surface,'drawCustom')
    assert join.index('guestJoinReady199()')<join.index('d.getName()')
    assert 'PasswordRequest199' in join and 'requestPassword199' in join and 'lan198.join(id,entered,this::requestPassword199)' in join
    assert 'roomField198(false)' not in discover and 'drawHostSummary200(c,setup)' in custom
    summary=method(surface,'drawHostSummary200')
    assert summary.index('body(c,')<summary.index('drawHostPassword199(')
    assert 'resumeHostSetup199()' in method(surface,'loadSlot') and 'nearby.reload(' in method(surface,'loadSlot')
    assert 'restoreConnection200()' in method(surface,'showNearby') and 'NativeNearby.preferred199(activity)' in method(surface,'restoreConnection200') and 'hosting?roomPassword198:""' in method(surface,'openNearby')
    print('PASS permission guard, host positioning, fresh and saved host routes, guest lookup and default-choice wiring')

if __name__=='__main__':run()
