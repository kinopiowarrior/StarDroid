#!/usr/bin/env python3
"""Compile the Android C++ engine, original-asset decoders, and computer opponent."""
import concurrent.futures,json,pathlib,subprocess,os,sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
os.environ.setdefault('SOURCE_DATE_EPOCH','1791849600')
abi=sys.argv[1] if len(sys.argv)>1 else 'arm64-v8a'
triple={'arm64-v8a':'aarch64-linux-android','x86_64':'x86_64-linux-android'}[abi]
tools=pathlib.Path(os.environ.get('STARDROID_ANDROID_TOOLS',os.environ.get('OPENBW_ANDROID_TOOLS',ROOT/'.tools')))
ndk=tools/'android-ndk-r27d'
windows=os.name=='nt'
bin=ndk/('toolchains/llvm/prebuilt/windows-x86_64/bin' if windows else 'toolchains/llvm/prebuilt/linux-x86_64/bin')
cxx=bin/('clang++.exe' if windows else triple+'26-clang++');cc=bin/('clang.exe' if windows else triple+'26-clang')
# Materialized SDK files may lose executable mode bits; restore the tool directory.
for executable in bin.iterdir():
    if executable.is_file() and not os.access(executable, os.X_OK):
        executable.chmod(executable.stat().st_mode | 0o111)
stage=ROOT/'native-engine';out=ROOT/'native-libs'/abi;out.mkdir(parents=True,exist_ok=True)
def run(*args):
    if windows and args[0] in (cc,cxx):
        args=(args[0],'--target='+triple+'26','-no-canonical-prefixes','-fintegrated-cc1',
              '-resource-dir='+str(bin.parent/'lib/clang/18'),'--sysroot='+str(bin.parent/'sysroot'),*args[1:])
    subprocess.run([str(x) for x in args],check=True,cwd=ROOT)
# Prepare once before parallel ABI builds; normal standalone builds still prepare.
if '--skip-prepare' not in sys.argv:run(sys.executable,ROOT/'scripts/prepare_native.py')
base=[cxx,'-std=c++17','-O2','-fPIC','-Wno-deprecated-declarations']
from build_vpx import build_vpx
from build_unrar import build_unrar
vpx_source,vpx_library=build_vpx(abi,tools)
unrar_source,unrar_library=build_unrar(abi,tools)
unrar_plan=json.loads((ROOT/'third_party/unrar/BUILD.json').read_text())
casc=ROOT/'third_party/casclib'
casc_plan=json.loads((casc/'BUILD.json').read_text())
casc_objects=ROOT/'build-native/casclib'/abi
casc_objects.mkdir(parents=True,exist_ok=True)
casc_flags=['-O2','-fPIC','-Wno-deprecated-declarations','-I'+str(casc/'src')]
casc_flags += ['-D'+name for name in casc_plan['defines']]
def compile_casc(name):
    relative=pathlib.PurePosixPath(name)
    if relative.is_absolute() or '..' in relative.parts:
        raise RuntimeError('Invalid CascLib build input')
    source=casc/name
    target=casc_objects/(name.replace('/','_')+'.o')
    compiler=cc if source.suffix=='.c' else cxx
    language=[] if source.suffix=='.c' else ['-std=c++17']
    run(compiler,*language,*casc_flags,'-c',source,'-o',target)
    return target
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
    casc_inputs=list(pool.map(compile_casc,casc_plan['sources']))
run(cc,'-O2','-fPIC','-shared',ROOT/'vendor/libsmacker/smacker.c','-Wl,-soname,libsmacker.so','-Wl,-z,max-page-size=16384','-o',out/'libsmacker.so')
run(*base,'-shared','-static-libstdc++','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-I'+str(stage),'-I'+str(stage/'ui'),'-I'+str(stage/'web'),'-I'+str(casc/'src'),'-I'+str(vpx_source),ROOT/'native/runtime.cpp',ROOT/'native/gpu_renderer.cpp',ROOT/'native/gpu_presenter132.cpp',ROOT/'native/generated/wasm_backend.cpp',ROOT/'native/remastered/casc_import.cpp',ROOT/'native/remastered/webm_jni.cpp',*casc_inputs,vpx_library,'-L'+str(out),'-lsmacker','-ljnigraphics','-lGLESv3','-lEGL','-landroid','-ldl',*['-l'+name for name in casc_plan['libraries']],'-Wl,-z,max-page-size=16384','-Wl,-soname,libopenbw.so','-o',out/'libopenbw.so')
# Keep the archive parser separate from the simulation and graphics library.
run(*base,'-shared','-static-libstdc++','-pthread','-I'+str(unrar_source),*['-D'+name for name in unrar_plan['defines']],ROOT/'native/archive/rar_extract.cpp',ROOT/'native/archive/rar_jni.cpp',unrar_library,*['-l'+name for name in unrar_plan['libraries']],'-Wl,--version-script,'+str(ROOT/'native/archive/exports.map'),'-Wl,--no-undefined-version','-Wl,-z,max-page-size=16384','-Wl,-soname,libstardroid_archive.so','-o',out/'libstardroid_archive.so')
run(bin/('llvm-strip.exe' if windows else 'llvm-strip'),'--strip-unneeded',out/'libopenbw.so',out/'libsmacker.so',out/'libstardroid_archive.so')
print('Native libraries ready:',abi)
