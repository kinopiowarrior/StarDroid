#!/usr/bin/env python3
"""Compare the production bloom pass with a Gaussian pixel oracle and imported game textures."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile
import time
import uuid

ROOT=Path(__file__).resolve().parents[1]
PIN='49b5d9ce539f5eeda80ba8d5a217a2200bdcb464'
LIGHTING='scr-render/src/main/java/org/fogofwarlabs/sc4j/scr/render/hd/HdLighting.java'


def verify_reference(oracle):
    source=subprocess.check_output(['git','-C',oracle,'show',PIN+':'+LIGHTING],text=True)
    for value in ('0.227027','0.1945946','0.1216216','0.054054','0.016216','1.1'):
        if value not in source: raise ValueError('Reference kernel changed')


def build(binary,include,ndk,abi):
    unit=ROOT/'tests/native_bloom204.cpp'
    renderer=ROOT/'native/gpu_renderer.cpp'
    if ndk:
        triples={'x86_64':'x86_64-linux-android','arm64-v8a':'aarch64-linux-android'}
        compiler=next((ndk/'toolchains/llvm/prebuilt').glob('*/bin/'+triples[abi]+'26-clang++'))
        command=[compiler,'-std=c++17','-O2','-static-libstdc++',unit,renderer,'-lEGL','-lGLESv3','-llog','-landroid']
    else:
        command=['c++','-std=c++17','-O2','-pthread','-DUSE_OZONE','-I'+str(include),unit,renderer,'-l:libEGL.so.1','-l:libGL.so.1']
    subprocess.run([*command,'-o',binary],check=True)


def device_run(adb,binary,assets):
    def call(*argv): return subprocess.check_output([adb,*map(str,argv)],text=True).strip()
    remote='/data/local/tmp/stardroid-bloom-'+uuid.uuid4().hex
    try:
        call('shell','mkdir -p '+remote+'/pack')
        call('push',binary,remote+'/check')
        # The two sources with authored visible bloom in the installed 31-animation fixture.
        for name in ('main_063.anim','main_122.anim'):
            call('push',assets/name,remote+'/pack/'+name)
        call('shell',f'cd {remote} && chmod 700 check && (nice -n 10 ./check pack >log 2>&1; echo $? >done) </dev/null >/dev/null 2>&1 &')
        until=time.monotonic()+240
        while not call('shell',f'if [ -f {remote}/done ]; then cat {remote}/done; fi'):
            if time.monotonic()>=until: raise TimeoutError('Android render did not finish')
            time.sleep(2)
        log=call('shell','cat '+remote+'/log')
        if call('shell','cat '+remote+'/done')!='0': raise RuntimeError(log)
        return log
    finally:
        call('shell','rm -rf '+remote)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--assets',type=Path,required=True,help='Imported HD2 sprite pack')
    p.add_argument('--oracle',type=Path,required=True,help='Upstream SC4J-SCR checkout')
    p.add_argument('--include',type=Path,help='Host GLES/EGL headers')
    p.add_argument('--ndk',type=Path,help='Android NDK for a connected-device run')
    p.add_argument('--adb',default='adb')
    p.add_argument('--binary',type=Path,help='Existing build of tests/native_bloom204.cpp')
    args=p.parse_args()
    verify_reference(args.oracle)
    with tempfile.TemporaryDirectory() as temp:
        native=args.binary.resolve() if args.binary else Path(temp)/'bloom'
        abi=subprocess.check_output([args.adb,'shell','getprop ro.product.cpu.abi'],text=True).strip() if args.ndk else None
        if not args.binary:
            if not(args.ndk or args.include): p.error('Supply --include or --ndk to build the test.')
            build(native,args.include,args.ndk,abi)
        if args.ndk: log=device_run(args.adb,native,args.assets.resolve())
        else: log=subprocess.check_output([native,args.assets.resolve()],text=True,env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'))
        result=next(json.loads(line[7:]) for line in log.splitlines() if line.startswith('RESULT '))
        assert result['passed']
        print(json.dumps(result,indent=2))
