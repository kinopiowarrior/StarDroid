#!/usr/bin/env python3
"""Exercise the shared Android/PC lobby renderer and its real button callbacks."""
from pathlib import Path
import shutil
import subprocess
import tempfile
from run_room_picker199 import method

ROOT = Path(__file__).resolve().parents[1]
SURFACE = ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java'
TEMPLATE = ROOT/'tests/SharedLobby202.java.in'

if __name__ == '__main__':
    jdk = ROOT/'.tools/jdk-17.0.21+9/bin'
    if not (jdk/'javac').is_file():
        jdk = Path(shutil.which('javac') or 'javac').resolve().parent
    with tempfile.TemporaryDirectory(prefix='stardroid-lobby-') as tmp:
        source = method(SURFACE.read_text(), 'private void drawNearby(')
        output = Path(tmp)/'SharedLobby202.java'
        output.write_text(TEMPLATE.read_text().replace('/* shared renderer */', source))
        subprocess.run([jdk/'javac', '-encoding', 'UTF-8', str(output)], check=True)
        subprocess.run([jdk/'java', '-cp', tmp, 'SharedLobby202'], check=True)
