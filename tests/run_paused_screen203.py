#!/usr/bin/env python3
"""Check pause selection and whole-frame presentation, including an actual external EGLImage."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from run_room_picker199 import JAVA, ROOT, method


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', type=Path)
    args = parser.parse_args()
    tests = ROOT / 'tests'
    surface = (JAVA / 'NativeSurface.java').read_text()
    room = (JAVA / 'RoomMatch.java').read_text()
    jdk = Path(os.environ.get('JAVA_HOME', ROOT / '.tools/jdk-17.0.21+9')) / 'bin'
    signatures = ('private boolean gameModalPauses151(', 'private boolean pausedPicture203(',
                  'private static Paint pauseFilter203(', 'private void drawLegacyFrame203(')
    harness = (tests / 'PausedScreen203Test.java.in').read_text().replace(
        '// SURFACE_METHODS', '\n'.join(method(surface, sig) for sig in signatures)).replace(
        '// TRANSPORT_METHOD', method(room, 'boolean transportPaused203('))
    with tempfile.TemporaryDirectory(prefix='stardroid-pause203-') as directory:
        work = Path(directory)
        java_file = work / 'PausedScreen203Test.java'
        java_file.write_text(harness)
        subprocess.run([str(jdk / 'javac'), str(java_file)], check=True)
        state = subprocess.check_output([str(jdk / 'java'), '-cp', str(work), 'PausedScreen203Test'], text=True).strip()
        ndk = Path(os.environ.get('ANDROID_NDK_HOME', ROOT / '.tools/android-ndk-r27d'))
        include = ndk / 'toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include'
        for name in ('KHR', 'EGL', 'GLES2', 'GLES3'):
            shutil.copytree(include / name, work / name)
        binary = work / 'paused_screen'
        subprocess.run(['g++', '-std=c++17', '-DUSE_OZONE', '-O2', '-I' + str(work),
                        str(tests / 'native_paused_screen203.cpp'), '-l:libGL.so.1',
                        '-l:libEGL.so.1', '-o', str(binary)], check=True)
        pixels = subprocess.check_output([str(binary)], text=True,
                                         env=dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1')).strip()
    result = {'passed': True, 'stateAndCanvas': state, 'composedPixels': pixels,
              'coverage': 'Two-plane world plus UI and flattened CPU texture, opaque HUD, translucent UI, transparent pixels, nearest and linear, external EGLImage, zero saturation during pause and byte-exact return to color.',
              'environment': 'Host Mesa GLES and production Java methods with a recording Canvas.'}
    if args.report:
        args.report.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result))


if __name__ == '__main__':
    main()
