#!/usr/bin/env python3
"""Exercise the GLES renderer, stock game loop, interface caches and HD worker."""
import argparse
import importlib.util
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
TESTS = ROOT / 'tests'


def load(name):
    spec = importlib.util.spec_from_file_location(name, TESTS / (name + '.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def glyphs(work, face):
    fonts = load('run_remastered_fonts127')
    java = ROOT / '.tools/jdk-17.0.21+9/bin'
    if not (java/'javac').exists():
        java = Path(os.environ['JAVA_HOME'])/'bin' if os.environ.get('JAVA_HOME') else Path(shutil.which('javac')).resolve().parent
    work.mkdir(exist_ok=True)
    directory = work/'generation/font'
    directory.mkdir(parents=True,exist_ok=True)
    for name in ('eurostile-reg.ttf','bl.ttf'):
        shutil.copyfile(face,directory/name)
    files=[]
    for name, body in fonts.STUBS.items():
        if name.endswith('FontHarness.java'): continue
        f=work/'src'/name
        f.parent.mkdir(parents=True,exist_ok=True)
        f.write_text(body)
        files.append(f)
    classes=work/'classes'
    classes.mkdir(exist_ok=True)
    subprocess.run([java/'javac','--release','8','-d',classes,*files,fonts.SOURCE,TESTS/'GlyphCache198Test.java'],check=True)
    subprocess.run([java/'java','-Xmx192m','-Djava.awt.headless=true','-cp',classes,'org.openbw.androidtest.GlyphCache198Test',directory.parent],check=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('core','include','work'): parser.add_argument('--'+name,type=Path,required=True)
    parser.add_argument('--font',type=Path,default=Path('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'))
    parser.add_argument('--baseline',type=Path,help='Optional extracted 1.9.16 source directory for Classic transfer comparison')
    args=parser.parse_args(); work=args.work.resolve();work.mkdir(parents=True,exist_ok=True)
    tool=ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++'
    compiler=[tool,'--target=x86_64-unknown-linux-gnu','--gcc-toolchain=/usr'] if tool.is_file() else ['c++']
    if os.environ.get('CXX'): compiler=[os.environ['CXX']]
    flags=['-std=c++17','-g0','-pthread']
    glflags=['-DUSE_OZONE','-D__GBM__','-I'+str(args.include.resolve())]
    libs=['-l:libGL.so.1','-l:libEGL.so.1']
    engine=['-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
    wraps=['-Wl,--wrap=glGetStringi,--wrap=glGetIntegerv,--wrap=eglGetProcAddress']
    env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1')
    def run(argv): subprocess.run(argv,cwd=ROOT,env=env,check=True)
    def build(name,src,options):
        exe=work/name;run([*compiler,*flags,*src,*options,'-o',exe]);return exe
    gpu_sources=[TESTS/'native_graphics198.cpp',ROOT/'native/gpu_renderer.cpp']
    run([build('graphics',gpu_sources,['-O1',*glflags,*libs,*wraps]),work/'shared-fixture'])
    if args.baseline:
        old=args.baseline.resolve(); tree=work/'baseline';(tree/'tests').mkdir(parents=True,exist_ok=True)
        for name in ('native','native-engine','vendor'):
            link=tree/name
            if link.is_symlink() and link.resolve()!=old/name: link.unlink()
            if not link.exists(): link.symlink_to(old/name,target_is_directory=True)
        for name in ('native_gpu132.cpp','gpu132_egl.h'): shutil.copy2(old/'tests'/name,tree/'tests'/name)
        shutil.copy2(gpu_sources[0],tree/'tests'/gpu_sources[0].name)
        exe=build('baseline-fog',[tree/'tests/native_graphics198.cpp',old/'native/gpu_renderer.cpp'],['-O1',*glflags,'-DSTARDROID_GRAPHICS_BASELINE198',*libs,*wraps]);run([exe])
    exe=build('worker',[TESTS/'native_async159.cpp'],['-O1']);run([exe,work/'worker-fixture'])
    exe=build('async-gpu',[TESTS/'native_async_gpu159.cpp',gpu_sources[1]],['-O1',*glflags,*libs]);run([exe,work/'gpu-fixture'])
    effects=load('run_render165');stage=work/'effects';stage.mkdir(exist_ok=True)
    effects.fixtures(stage/'fixtures');shutil.copytree(ROOT/'native',stage/'native',dirs_exist_ok=True,ignore=shutil.ignore_patterns('generated'))
    (stage/'tests').mkdir(exist_ok=True)
    for name in ('native_render165.cpp','native_gpu132.cpp','render165_extra.h','render165_fog.h','render165_underlay.h','gpu132_egl.h'):shutil.copy2(TESTS/name,stage/'tests'/name)
    effects.instrument(stage)
    driver=stage/'tests/native_render165.cpp';body=driver.read_text();driver.write_text(body[:body.index('int main(int argc,char**argv){try{')]+(TESTS/'effects198_main.cpp.in').read_text())
    exe=build('effects-renderer',[driver,stage/'native/gpu_renderer.cpp'],['-O1',*glflags,*libs]);run([exe,stage/'fixtures'])
    run(['cc','-O2','-c','vendor/libsmacker/smacker.c','-o',work/'smacker.o']);run([*compiler,*flags,'-O0','-w',*engine,'-c','native/generated/wasm_backend.cpp','-o',work/'backend.o'])
    backend=[work/'backend.o',work/'smacker.o']
    exe=build('fog-filter',[TESTS/'native_fog_filter198.cpp',*backend],['-O1','-w',*engine]);run([exe])
    if args.baseline:
        for source in (old/'tests').iterdir():
            target=tree/'tests'/source.name
            if not target.exists(): target.symlink_to(source)
        shutil.copy2(TESTS/'native_fog_filter198.cpp',tree/'tests/native_fog_filter198.cpp')
        base_engine=[('-I'+str(old/flag[2:])) if flag.startswith('-I') else flag for flag in engine]
        exe=build('baseline-filter',[tree/'tests/native_fog_filter198.cpp',*backend],['-O1','-w',*base_engine]);run([exe])
    exe=build('foliage-resource',[TESTS/'native_foliage198.cpp',*backend],['-O0','-w',*engine]);run([exe])
    exe=build('stock',[TESTS/'native_stock_graphics198.cpp',gpu_sources[1],*backend],['-O0','-w',*engine,*glflags,*libs]);run([exe,args.core.resolve()])
    load('run_render197').java_cache_probe(work)
    glyphs(work/'glyphs',args.font.resolve())
    print('PASS graphics rows 75, 76, 77, 78 and 85')

if __name__=='__main__': main()
