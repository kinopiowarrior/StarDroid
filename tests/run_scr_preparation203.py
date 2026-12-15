#!/usr/bin/env python3
"""Exercise the production PC initialization gate, session close, and cancellation races."""
from pathlib import Path
import shutil
import subprocess
import tempfile
from run_room_picker199 import method

ROOT = Path(__file__).resolve().parents[1]
JAVA = ROOT/'app/src/main/java/org/openbw/androidtest'

if __name__ == '__main__':
    src = (JAVA/'NativeSurface.java').read_text()
    client = (JAVA/'ScrLanClient200.java').read_text()
    tests = (ROOT/'tests/ScrPreparation203.java.in').read_text()
    tests = tests.replace('/* prepare method */', method(src, 'private void prepareScrGame203('))
    tests = tests.replace('/* session claim */', method(client, 'synchronized boolean claimPrepared203('))
    tests = tests.replace('/* session close */', method(client, 'public synchronized void close('))
    jdk = ROOT/'.tools/jdk-17.0.21+9/bin'
    if not (jdk/'javac').is_file():
        jdk = Path(shutil.which('javac') or 'javac').resolve().parent
    with tempfile.TemporaryDirectory(prefix='stardroid-start-') as tmp:
        file = Path(tmp)/'ScrPreparation203.java'
        file.write_text(tests)
        subprocess.run([jdk/'javac', '-encoding', 'UTF-8', file], check=True)
        subprocess.run([jdk/'java', '-cp', tmp, 'ScrPreparation203'], check=True)
