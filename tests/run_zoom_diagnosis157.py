#!/usr/bin/env python3
"""Reproduce platform rendering work with synthetic assets, without changing game code."""
import argparse,hashlib,json,os,struct,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def dds(size,alpha,color):
    head=bytearray(128)
    for offset,value in ((0,0x20534444),(4,124),(8,0x81007),(12,size),(16,size),(20,size*size),(76,32),(80,4),(84,0x35545844),(108,0x1000)):
        struct.pack_into('<I',head,offset,value)
    block=bytes([alpha,alpha])+bytes(6)+struct.pack('<HHI',color,0,0)
    return bytes(head)+block*((size//4)**2)
def grp(frames):
    data=b''.join(struct.pack('<IHHI',0,size,size,len(payload))+payload for size,payload in frames)
    return struct.pack('<IHH',len(data)+8,len(frames),0x1002)+data
def fixtures(pack):
    (pack/'hd2/tileset').mkdir(parents=True,exist_ok=True)
    (pack/'hd2/parallax').mkdir(parents=True,exist_ok=True)
    (pack/'hd2/tileset/platform.dds.vr4').write_bytes(grp([(64,dds(64,0,0)),(64,dds(64,255,0x3186))]))
    (pack/'hd2/parallax/star.dds.grp').write_bytes(grp([(16,dds(16,128,0xffff)) for _ in range(5)]))
    headers=[];stars=[]
    for layer in range(5):
        headers.append(struct.pack('<IHH',64,1024,1024))
        for i in range(64):
            stars.append(struct.pack('<6H',(i%8)*128+11+layer*13,(i//8)*128+17+layer*7,0,0,8,8))
    (pack/'hd2/parallax/star.spk').write_bytes(struct.pack('<II',5,48)+b''.join(headers)+b''.join(stars))
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--include',type=Path,required=True)
    p.add_argument('--work',type=Path,default=ROOT/'build-native/zoom-diagnosis157')
    p.add_argument('--report',type=Path,default=ROOT/'validation/zoom-diagnosis157.json')
    args=p.parse_args();args.work=args.work.resolve();args.work.mkdir(parents=True,exist_ok=True)
    dependencies=[ROOT/'native/gpu_renderer.cpp',ROOT/'native/gpu_renderer.h',*sorted((ROOT/'native/remastered').glob('*.h')),
      ROOT/'tests/native_gpu132.cpp',ROOT/'tests/gpu132_egl.h',ROOT/'tests/native_zoom_diagnosis157.cpp',Path(__file__).resolve()]
    binding=lambda:{str(f.relative_to(ROOT)):sha(f) for f in dependencies}
    before=binding();pack=args.work/'synthetic';fixtures(pack)
    stage=args.work/'instrumented';stage.mkdir(exist_ok=True)
    source=(ROOT/'native/gpu_renderer.cpp').read_text()
    # Count GPU-to-GPU copies in a private build; no production source mutation.
    source=source.replace('glCopyTexSubImage2D(', 'countedCopy157(')
    header='''#include <GLES3/gl3.h>
#include <cstdint>
uint64_t copies157=0,copyPixels157=0;
static void countedCopy157(GLenum target,GLint level,GLint xo,GLint yo,GLint x,GLint y,GLsizei w,GLsizei h){
 ++copies157;copyPixels157+=uint64_t(w)*h;glCopyTexSubImage2D(target,level,xo,yo,x,y,w,h);
}
'''
    instrumented=stage/'gpu_renderer.cpp';instrumented.write_text(header+source)
    exe=args.work/'zoom157'
    cmd=['g++','-std=c++17','-O2','-g0','-DUSE_OZONE','-I'+str(args.include.resolve()),'-I'+str(ROOT/'native'),
         str(ROOT/'tests/native_zoom_diagnosis157.cpp'),str(instrumented),'-l:libGL.so.1','-l:libEGL.so.1','-o',str(exe)]
    subprocess.run(cmd,check=True,cwd=ROOT)
    result=subprocess.run([exe,pack,args.work],text=True,capture_output=True,cwd=ROOT,
      env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),timeout=240)
    (args.work/'run.log').write_text(result.stdout+result.stderr)
    if result.returncode: raise RuntimeError(result.stdout[-3000:]+result.stderr[-3000:])
    records=lambda prefix:[json.loads(line[len(prefix):]) for line in result.stdout.splitlines() if line.startswith(prefix)]
    benches=records('BENCH ');cache=records('CACHE ');summary=records('RESULT ')[0]
    assert len(benches)==15 and summary['passed'] and summary['cpuGpuPixelCases']==5
    assert all(b['readbackPixels']==0 for b in benches)
    assert all(cache[0][key]==cache[1][key] for key in ('draws','uploads','bytes','copies','assetBytes'))
    assert before==binding(),'Source changed during diagnosis'
    report={'passed':True,'scope':'Synthetic platform art and stars through production terrain/GLES. This is not the retail mission and not an Android phone benchmark. Five exact CPU/GPU output comparisons. Two warmups and five measured frames per case; software completion time includes the host driver. Counter-only GPU copy wrapper in a private source copy. No production fix applied.',
      'mission':{'id':'expprotoss05','title':'The Battle of Braxis','retailMissionAvailable':False},
      'driver':next(s[7:] for s in result.stdout.splitlines() if s.startswith('DRIVER ')),
      'sourceSha256':before,'syntheticInputSha256':{str(f.relative_to(pack)):sha(f) for f in sorted(pack.rglob('*')) if f.is_file()},
      'instrumentedRendererSha256':sha(instrumented),'binarySha256':sha(exe),'logSha256':sha(args.work/'run.log'),
      'captureSha256':sha(args.work/'synthetic-platform.ppm'),'result':summary,'benchmarks':benches,'cacheComparison':cache,
      'hardwarePerformanceEvidence':False}
    args.report.parent.mkdir(parents=True,exist_ok=True);args.report.write_text(json.dumps(report,indent=2)+'\n')
    print(result.stdout);print(args.report)
if __name__=='__main__':main()
