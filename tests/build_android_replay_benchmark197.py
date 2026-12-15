#!/usr/bin/env python3
"""Build an Android 26+ headless replay probe on a host with the Android NDK."""
import argparse
from pathlib import Path
import shlex
import subprocess

ROOT = Path(__file__).resolve().parents[1]

def main():
    p = argparse.ArgumentParser(description=__doc__, epilog="""Run the printed commands on a connected device.
        Its core directory must contain StarDat.mpq, BrooDat.mpq and patch_rt.mpq readable by adb shell.
        Supply any supported replay of at least 1000 frames. The five CPU_WINDOW and WINDOW values are
        process CPU time and elapsed milliseconds per 1000 frames. Parsing, loading and rendering are outside the windows.""")
    p.add_argument('--ndk', type=Path, required=True)
    p.add_argument('--work', type=Path, required=True)
    p.add_argument('--abi', choices=('arm64-v8a','x86_64'), default='arm64-v8a')
    args = p.parse_args()
    triple = 'aarch64' if args.abi=='arm64-v8a' else 'x86_64'
    dirs = list((args.ndk / 'toolchains/llvm/prebuilt').glob('*/bin'))
    if len(dirs)!=1: p.error('Expected the NDK host LLVM bin directory')
    tool = dirs[0].resolve() / (triple + '-linux-android26-clang')
    cxx = str(tool) + '++'
    builds = args.work.resolve() / args.abi
    builds.mkdir(parents=True, exist_ok=True)
    flags = ['-O1','-g0','-ffunction-sections','-fdata-sections']
    cpp = [cxx, *flags, '-std=c++17','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE',
           '-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
    def run(command): subprocess.run(command,cwd=ROOT,check=True)
    objects = []
    for source in ['vendor/libsmacker/smacker.c','native/generated/wasm_backend.cpp','tests/native_replays197.cpp']:
        obj = builds / (Path(source).stem+'.o')
        compiler = [tool,*flags] if source.endswith('.c') else cpp
        run([*compiler,'-c',source,'-o',obj])
        objects.append(obj)
    executable = builds / 'stardroid-replay-benchmark'
    run([cxx, '-pie','-Wl,--gc-sections','-Wl,-z,max-page-size=16384','-static-libstdc++',*objects,
         '-landroid','-ljnigraphics','-lGLESv3','-llog','-o',executable])
    run([dirs[0].resolve()/'llvm-strip','--strip-unneeded',executable])
    print('adb push '+shlex.quote(str(executable))+' /data/local/tmp/stardroid-replay-benchmark')
    print('adb shell chmod 700 /data/local/tmp/stardroid-replay-benchmark')
    print('adb shell /data/local/tmp/stardroid-replay-benchmark /data/local/tmp/stardroid-core benchmark /data/local/tmp/stardroid-match.rep')

if __name__=='__main__':
    main()
