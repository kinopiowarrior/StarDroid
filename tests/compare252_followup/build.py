"""Build host-only probes. Run scripts/prepare_native.py before this step."""
from pathlib import Path
import argparse,os,sys,subprocess,concurrent.futures
here=Path(__file__).resolve().parent
root=here.parents[1]
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('data',type=lambda x:Path(x).resolve())
ap.add_argument('output',type=lambda x:Path(x).resolve())
ap.add_argument('--jobs',type=int,default=1)
ap.add_argument('--zlib',type=lambda x:Path(x).resolve(),help='Prefix with include/zlib.h and lib/libz.a')
args=ap.parse_args()
data,out=args.data,args.output
if not (root/'native-engine/web/campaign_ai.h').exists():ap.error('prepare native-engine first')
out.mkdir(exist_ok=False,parents=True)
(out/'dat').mkdir()
win=os.name=='nt'
def exe(name):return out/(name+('.exe' if win else ''))
def run(*cmd,cwd=root,dest=None):
    with open(dest or os.devnull,'wb') as output:
        subprocess.run(cmd,cwd=cwd,check=True,stdin=subprocess.DEVNULL,stdout=output)
def include(path):return '-I'+str(path)
cc,cxx=os.getenv('CC','gcc'),os.getenv('CXX','g++')
flags=['-std=c++17','-g0','-w','-pthread','-ffunction-sections','-fdata-sections',
       '-fno-strict-aliasing','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
includes=[include(root/'tests'/folder) for folder in ('','compare236','compare246','compare249')]
link=[out/'backend.o',out/'smacker.o','-Wl,--gc-sections']
if win:
    flags+=['-Wa,-mbig-obj','-include',here/'win/winprobe.h',include(root/'tests/win32'),include(here/'win')]
    link+=['-Wl,--stack,33554432']
if args.zlib:
    flags+=[include(args.zlib/'include')]
    link+=[args.zlib/'lib/libz.a']
else:link+=['-lz']
flags+=includes+['-Inative','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
observer=out/'observer'
run(sys.executable,here/'instrument.py',observer)
run(sys.executable,here.parent/'compare247/driver.py',out/'match.cpp')
run(cc,'-O2','-c','vendor/libsmacker/smacker.c','-o',out/'smacker.o')
run(cxx,*flags,'-O0','-c','native/generated/wasm_backend.cpp','-o',out/'backend.o')
probes={
    'campaign_trace':observer/'tests/campaign_trace.cpp','match':out/'match.cpp',
    'web':here.parent/'compare251/web.cpp','area':here.parent/'compare251/area.cpp',
    'extract':here.parent/'retail244.cpp','ai_probe':here/'ai_probe.cpp','omega':here/'omega.cpp'}
def build(name):
    opts='-O1' if name in ('match','campaign_trace') else '-O0'
    run(cxx,*flags,opts,probes[name],*link,'-o',exe(name),cwd=observer if name=='campaign_trace' else root)
    print('built',name,flush=True)
with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
    list(pool.map(build,probes))
for name,src in [('tables','compare247/metadata.cpp'),('overlays','compare244/overlays.cpp'),('geometry','compare248/geometry.cpp')]:
    run(cxx,*flags,'-O1',here.parent/src,'-o',exe(name))
run(exe('tables'),out/'delta')
run(exe('extract'),data,out/'dat')
files=[data/n for n in ('patch_rt.mpq','BrooDat.mpq','StarDat.mpq')]
run(exe('overlays'),*files,dest=out/'dat/damage.tsv')
run(exe('geometry'),*files,dest=out/'geometry.tsv')
print('Probes and local data ready',out)
