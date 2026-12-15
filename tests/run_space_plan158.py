#!/usr/bin/env python3
"""Private empty-space prototype; does not change or build production game code."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, os, shutil, subprocess

ROOT = Path(__file__).resolve().parents[1]
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--include', type=Path, required=True)
    args = parser.parse_args()
    work = ROOT / 'build-native/space-plan158'
    work.mkdir(parents=True, exist_ok=True)
    recipe = ROOT / 'tests/run_zoom_diagnosis157.py'
    spec = importlib.util.spec_from_file_location('fixture157', recipe)
    fixture = importlib.util.module_from_spec(spec); spec.loader.exec_module(fixture)
    pack = work / 'synthetic'; fixture.fixtures(pack)
    inputs = [ROOT/'native/gpu_renderer.cpp', ROOT/'native/gpu_renderer.h',
              *sorted((ROOT/'native/remastered').glob('*.h')),
              ROOT/'tests/native_gpu132.cpp', ROOT/'tests/gpu132_egl.h',
              ROOT/'tests/native_zoom_diagnosis157.cpp', recipe, Path(__file__).resolve()]
    binding = lambda: {str(p.relative_to(ROOT)):sha(p) for p in inputs}
    before = binding(); results = {}
    for variant in ('baseline', 'empty_tile_prototype', 'empty_row_end_prototype'):
        stage = work / variant
        (stage/'native/remastered').mkdir(parents=True, exist_ok=True)
        (stage/'tests').mkdir(exist_ok=True)
        for source in inputs:
            if str(source.relative_to(ROOT)).startswith(('native/', 'tests/')):
                target = stage / source.relative_to(ROOT)
                target.parent.mkdir(parents=True, exist_ok=True); shutil.copyfile(source,target)
        terrain = stage/'native/remastered/terrain.h'
        if variant != 'baseline':
            source = terrain.read_text()
            old = 'bool opaque = true;'
            assert source.count(old) == 1
            source = source.replace(old, old+'\n        bool empty_alpha158 = true;')
            old = 'fresh.opaque &= c[3]==255;'
            assert source.count(old) == 1
            source = source.replace(old, old+'\n                fresh.empty_alpha158 &= c[3]==0;')
            old = '        const auto* texels=(effects_enabled_'
            assert source.count(old) == 1
            # This deliberately narrow probe excludes effects/creep. An empty
            # tile contributes no pixels; pending Classic underlays still flush
            # at the existing next draw/fog/final barrier.
            source = source.replace(old, '        if (tile->empty_alpha158 && !effects_enabled_ && !creep) return true;\n'+old)
            terrain.write_text(source)
        renderer = stage/'native/gpu_renderer.cpp'
        source = renderer.read_text().replace('glCopyTexSubImage2D(', 'countedCopy157(')
        renderer.write_text('''#include <GLES3/gl3.h>
#include <cstdint>
uint64_t copies157=0,copyPixels157=0;
static void countedCopy157(GLenum t,GLint l,GLint xo,GLint yo,GLint x,GLint y,GLsizei w,GLsizei h){
 ++copies157;copyPixels157+=uint64_t(w)*h;glCopyTexSubImage2D(t,l,xo,yo,x,y,w,h);
}
'''+source)
        test = stage/'tests/native_zoom_diagnosis157.cpp'
        source = test.read_text().replace('sample=-2;sample<5','sample=-1;sample<1').replace('/5', '/1')
        if variant == 'empty_row_end_prototype':
            old = '  for(int y=0;y<f.shown;y+=32)for(int x=0;x<f.w;x+=32) {'
            assert source.count(old)==1
            source = source.replace(old, '  for(int y=0;y<f.shown;y+=32){for(int x=0;x<f.w;x+=32) {')
            old = '  }\n };\n const char* names[]='
            assert source.count(old)==1
            source = source.replace(old, '  }f.detail.finish_gpu();}\n };\n const char* names[]=')
        old = '  compare(std::string("platform-")+names[mode],expected,accelerated.output(),0);'
        assert source.count(old)==1
        source = source.replace(old, old+'''
  std::ofstream capture(std::string(argv[2])+"/case-"+std::to_string(mode)+".rgba",std::ios::binary);
  capture.write(reinterpret_cast<const char*>(expected.data()),expected.size());
''')
        test.write_text(source)
        exe = stage/'probe'
        build = subprocess.run(['g++','-std=c++17','-O2','-g0','-DUSE_OZONE',
            '-I'+str(args.include.resolve()), '-I'+str(stage/'native'), str(test),str(renderer),
            '-l:libGL.so.1','-l:libEGL.so.1','-o',str(exe)],capture_output=True,text=True)
        (stage/'compile.log').write_text(build.stdout+build.stderr)
        if build.returncode: raise RuntimeError(build.stderr[-4000:])
        run = subprocess.run([exe,pack,stage],capture_output=True,text=True,
                             env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),timeout=180)
        (stage/'run.log').write_text(run.stdout+run.stderr)
        if run.returncode: raise RuntimeError(run.stdout[-2000:]+run.stderr[-2000:])
        records = lambda prefix:[json.loads(s[len(prefix):]) for s in run.stdout.splitlines() if s.startswith(prefix)]
        summary = records('RESULT ')[0]
        assert summary['passed'] and summary['cpuGpuPixelCases']==5
        frames = {p.name:sha(p) for p in sorted(stage.glob('case-*.rgba'))}
        assert len(frames)==5
        results[variant] = {'result':summary,'benchmarks':records('BENCH '), 'frames':frames,
            'prototypeTerrainSha256':sha(terrain),'instrumentedRendererSha256':sha(renderer),
            'compiledTestSha256':sha(test),'binarySha256':sha(exe),'logSha256':sha(stage/'run.log')}
    assert all(results['baseline']['frames']==r['frames'] for r in results.values()), 'Prototype changed pixels'
    assert binding()==before, 'Production inputs changed during probe'
    report = {'passed':True,'sourceSha256':before,'productionChanged':False,
        'hardwarePerformanceEvidence':False,'exactBeforeAfterFramesPerPrototype':5,'results':results,
        'scope':'Two private-copy prototypes skip fully transparent non-creep terrain tiles only with effects off; the second additionally flushes at each terrain row end. Five synthetic frames for each match baseline exactly; all variants independently match CPU and real Mesa GLES. One warmup and one counted frame at each zoom/scene. Counts, not host timings, support the plan.',
        'limits':['Not a shipping change. No real mission, phone, full terrain fallback/creep/effects/fog matrix or original HD pack.','Skipping zero-alpha tiles has only this bounded prototype evidence. Star batching and other recommendations are unimplemented analysis.']}
    path=ROOT/'validation/space-plan158.json';path.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'report':str(path),'exactFrames':5,'productionChanged':False}))

if __name__=='__main__': main()
