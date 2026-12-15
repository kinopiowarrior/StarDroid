#!/usr/bin/env python3
"""Check recorded Remastered LAN datagrams and the real IPv4 multicast socket on loopback."""
import subprocess
import tempfile
import shutil
from pathlib import Path

root = Path(__file__).resolve().parents[1]
src = root / 'app/src/main/java/org/openbw/androidtest'
jdk = root / '.tools/jdk-17.0.21+9/bin'
javac = shutil.which('javac') or str(jdk/'javac')
java = str(Path(javac).with_name('java'))
with tempfile.TemporaryDirectory(prefix='remastered-lan200-') as tmp:
    subprocess.run([javac, '-source', '8', '-target', '8', '-Xlint:-options', '-d', tmp, src/'RemasteredMdns200.java',
                    src/'RemasteredLanBrowser200.java', root/'tests/RemasteredLan200Test.java'], check=True)
    subprocess.run([java, '-cp', tmp, 'org.openbw.androidtest.RemasteredLan200Test',
                    root/'tests/fixtures/remastered-lan200'], check=True)
