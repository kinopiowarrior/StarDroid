#!/usr/bin/env python3
"""Compare cached minimap bytes with the retained production renderer."""
from pathlib import Path
import argparse, fcntl, hashlib, json, os, shlex, subprocess, zipfile
ROOT=Path(__file__).resolve().parents[1]
BASE='0fd0acd55c4cff65d2df7c830954b2a983f16f4ba3a9c2e4ab6fd2884aab6659'
def sha(p): return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def section(s):
    return s[s.index('\tvirtual void draw_minimap_pixels('):s.index('\n\tint replay_frame = 0;')]
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--development',action='store_true');ap.add_argument('--baseline',type=Path,default=ROOT.parent/'deliverables164/StarDroid-1.8.22-source.zip');a=ap.parse_args()
    assert sha(a.baseline)==BASE
    with zipfile.ZipFile(a.baseline) as archive:
        proof=json.loads(archive.read('StarDroid-1.8.22/validation/source-reproduction164.json'))
        baseline_tree=ROOT.parent/'StarDroid-1.8.22'
        header=baseline_tree/'native-engine/ui/ui.h'
        if not header.is_file():
            baseline_tree=ROOT/'build-native/minimap165/baseline/StarDroid-1.8.22'
            archive.extractall(baseline_tree.parent)
            subprocess.run(['python3','scripts/prepare_native.py'],cwd=baseline_tree,check=True,capture_output=True)
            header=baseline_tree/'native-engine/ui/ui.h'
        assert sha(header)==proof['preparedEngineSources']['ui/ui.h']
        old=header.read_text()
    assert section(old)==section((ROOT/'native-engine/ui/ui.h').read_text()),'Original minimap drawing changed'
    runtime=(ROOT/'native/runtime.cpp').read_text()
    guards={
      'generationQuery': 'if(id==68)return int(render_generation165&0x7fffffffu);',
      'closeInvalidation':'static void close_game(){\n invalidate_render_caches165();',
      'saveRestoreInvalidation':'static void restore_game(std::vector<uint8_t>& bytes) {\n invalidate_render_caches165();',
      'packInvalidation':'static int set_hd2_sprites(const std::string& directory, bool enabled) {\n    invalidate_render_caches165();',
      'cpuSeekPump':'if (native_replay::seeking) { invalidate_render_caches165(); native_replay::pump_seek(); }',
      'gpuSeekPump':'if(native_replay::seeking){invalidate_render_caches165();native_replay::pump_seek();}',
      'newBitmapCopy':'minimap_bitmap_version165==minimap_cache165.version()&&e->IsSameObject(minimap_bitmap165,b)',
      'alertBypass':'minimap_cache165.refresh(*g_ui,render_generation165,!g_ui->alerts.empty());',
      'weakBitmapRetention':'minimap_bitmap165=e->NewWeakGlobalRef(b);',
      'pausedCommandInvalidation':'if(op!=0&&op!=3&&op!=21&&op!=36&&op!=46&&op!=47&&op!=50)minimap_cache165.invalidate();',
    }
    for name,needle in guards.items():assert needle in runtime,name
    out=ROOT/'build-native/minimap165';out.mkdir(parents=True,exist_ok=True)
    flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')]]
    cxx=os.environ.get('CXX','g++');unit=ROOT/'tests/native_minimap165.cpp'
    backend=ROOT/'native/generated/wasm_backend.cpp'
    deps={Path(__file__).resolve(),unit,backend,ROOT/'native/runtime.cpp',ROOT/'native/minimap_cache165.h'}
    raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',str(unit),str(backend)],text=True,cwd=ROOT)
    for line in raw.replace('\\\n',' ').splitlines():
        for name in shlex.split(line.partition(':')[2]):deps.add((ROOT/name).resolve())
    bindings=lambda:{str(f.relative_to(ROOT)):sha(f) for f in deps if f.is_relative_to(ROOT)}
    before=bindings();exe=out/'probe'
    with open('/tmp/stardroid-compile165.lock','w') as lock,(out/'compile.log').open('w') as log:
        fcntl.flock(lock,fcntl.LOCK_EX)
        compile=subprocess.run([cxx,*flags,str(unit),str(backend),'-o',str(exe)],stdout=log,stderr=subprocess.STDOUT,cwd=ROOT)
        if compile.returncode:raise RuntimeError((out/'compile.log').read_text()[-8000:])
        run=subprocess.run([exe],text=True,capture_output=True,cwd=ROOT)
    (out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode()
    result=json.loads(next(line[7:] for line in run.stdout.splitlines() if line.startswith('RESULT ')))
    if a.development:print('Development only; changed sources:',[n for n,h in before.items() if sha(ROOT/n)!=h]);return
    assert before==bindings(),'Sources changed during verification; rerun after freeze'
    report={'passed':True,'build':165,'baselineSourceSha256':BASE,'sourceSha256':before,'sourceStable':True,
      'physicalAndroidTested':False,'result':result,'checks':result['checks'],'exactPixels':True,'originalMinimapRendererUnchanged':True,
      'eudBypass':True,'alertBypass':True,'lifecycleInvalidation':True,'workReduced':True,
      'jniWiringGuards':list(guards),'binarySha256':sha(exe),
      'limits':['Authored synthetic map and unit state use the actual production minimap renderer.','JNI bitmap identity/weak reference wiring is inspected and Android compiled, not run on a phone.','Work counts are measured; no physical Android FPS claim.']}
    target=ROOT/'validation/minimap-cache165.json';target.write_text(json.dumps(report,indent=2)+'\n');print(target)
if __name__=='__main__':main()
