#!/usr/bin/env python3
"""Measure process-cold startup on an unlocked Android device with the signed game and imported data."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile

def run():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--platform', type=Path, required=True, help='Android SDK platforms/android-35 directory')
    p.add_argument('--d8', required=True, help='Android SDK build-tools d8 executable')
    p.add_argument('--adb', default='adb', help='adb binary; use ANDROID_SERIAL to select a device')
    p.add_argument('--trials', type=int, default=3)
    args = p.parse_args()
    if args.trials < 1:
        p.error('expected one or more trials')
    source = Path(__file__).with_name('LaunchBench.java')
    platform = args.platform
    jars = [platform/'android.jar', platform/'uiautomator.jar', platform/'optional/android.test.base.jar']
    cp = os.pathsep.join(map(str, jars))
    with tempfile.TemporaryDirectory() as temp:
        directory = Path(temp)
        plain = directory/'bench.jar'
        dex = directory/'launch204.jar'
        subprocess.run(['javac', '--release', '8', '-cp', cp, '-d', temp, source], check=True)
        subprocess.run(['jar', 'cf', plain, '-C', temp, 'bench'], check=True)
        subprocess.run([args.d8, '--min-api', '23', '--lib', str(jars[0]), '--classpath', str(jars[1]),
                        '--classpath', str(jars[2]), '--output', dex, plain], check=True)
        remote = '/data/local/tmp/launch204.jar'
        subprocess.run([args.adb, 'push', dex, remote], check=True)
        for trial in range(args.trials):
            result = subprocess.check_output([args.adb, 'shell', 'uiautomator', 'runtest', remote,
                                              '-c', 'bench.LaunchBench#testLaunch'], text=True)
            match = re.search(r'LAUNCH_READY_MS (\d+) LOADING_SEEN_MS (-?\d+)', result)
            if not match or 'OK (1 test)' not in result:
                raise RuntimeError(result[-1500:])
            print(f'Trial {trial+1} {match.group(0)} OK (1 test)', flush=True)
if __name__ == '__main__':
    run()
