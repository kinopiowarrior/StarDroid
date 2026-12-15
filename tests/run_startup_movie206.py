#!/usr/bin/env python3
"""Run the production asynchronous startup timing with a controllable JNI codec boundary."""
from pathlib import Path
import os
import subprocess
import tempfile

from run_menu_layers131 import STUBS

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = Path("org/openbw/androidtest")
SRC = ROOT / "app/src/main/java" / PACKAGE


def main():
    jdk = Path(os.environ.get("JAVA_HOME", ROOT / ".tools/jdk-17.0.21+9"))
    source = (SRC / "Hd2Movie.java").read_text()
    replacements = {
        "native long nativeOpen(String path);": "long nativeOpen(String path){return 1;}",
        "native int[] nativeInfo(long handle);": "int[] nativeInfo(long handle){return new int[]{16,16,1000,50};}",
        "native void nativeFrame(long handle, long timeMs, Bitmap bitmap);":
            "void nativeFrame(long handle,long timeMs,Bitmap bitmap){StartupMovie206Test.decodeFrame();}",
        "native void nativeClose(long handle);": "void nativeClose(long handle){}",
    }
    for declaration, implementation in replacements.items():
        assert source.count(declaration) == 1, declaration
        source = source.replace(declaration, implementation)
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        fixture = work / "movie.webm"
        fixture.write_bytes(b"fixture")
        host_sources = dict(STUBS)
        host_sources[str(PACKAGE / "Hd2Movie.java")] = source
        source_paths = []
        for path, content in host_sources.items():
            file = work / path
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_text(content)
            source_paths.append(file)
        source_paths.extend([SRC / "LaunchTiming205.java", ROOT / "tests/StartupMovie206Test.java"])
        subprocess.run([jdk / "bin/javac", "--release", "8", "-d", work, *source_paths], check=True)
        subprocess.run([jdk / "bin/java", "-cp", work, "org.openbw.androidtest.StartupMovie206Test", fixture],
                       check=True, timeout=30)


if __name__ == "__main__":
    main()
