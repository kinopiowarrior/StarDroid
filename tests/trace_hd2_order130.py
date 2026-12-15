#!/usr/bin/env python3
"""Private O0 diagnostic: trace actual sprite sort order without changing production order."""
from pathlib import Path
import argparse,json,shutil,subprocess

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--snapshot',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--data',type=Path,required=True);p.add_argument('--pack',type=Path,required=True);p.add_argument('--map',type=Path,required=True);p.add_argument('--compile-only',action='store_true');p.add_argument('--run-only',action='store_true');args=p.parse_args()
 out=args.output.resolve();stage=out/'source';out.mkdir(parents=True,exist_ok=True)
 if not args.run_only:
  if stage.exists():shutil.rmtree(stage)
  shutil.copytree(args.snapshot/'source',stage)
  path=stage/'tests/native_hd2_regression130.cpp';s=path.read_text()
  anchor='using Pixels=std::vector<uint32_t>;'
  s=s.replace(anchor,anchor+"\nstruct OrderRow130{unsigned frame,sequence,depth,index;uintptr_t address;int x,y;unsigned count,images[16],poses[16],modifiers[16];};static OrderRow130 order_rows130[32768];static size_t order_count130=0;\n")
  anchor=' if(frame==15||frame==31)capture('
  assert anchor in s
  s=s.replace(anchor,''' size_t seq=0;for(const auto& item:g_ui->sorted_sprites){if(order_count130==32768)throw std::runtime_error("Trace capacity");auto& r=order_rows130[order_count130++];const auto* sp=item.second;r.frame=frame;r.sequence=seq++;r.depth=item.first;r.index=sp->index;r.address=reinterpret_cast<uintptr_t>(sp);r.x=sp->position.x;r.y=sp->position.y;r.count=0;for(const auto* im:ptr(sp->images)){if(r.count==16)break;unsigned at=r.count++;r.images[at]=unsigned(im->image_type->id);r.poses[at]=im->frame_index;r.modifiers[at]=unsigned(im->modifier);}}
''' + anchor)
  anchor=' auto sorted=times;'
  assert anchor in s
  s=s.replace(anchor,''' std::ofstream order(output/"order.tsv");for(size_t i=0;i<order_count130;++i){const auto& r=order_rows130[i];order<<r.frame<<'\\t'<<r.sequence<<'\\t'<<r.depth<<'\\t'<<r.index<<'\\t'<<reinterpret_cast<const void*>(r.address)<<'\\t'<<r.x<<'\\t'<<r.y;for(unsigned j=0;j<r.count;++j)order<<'\\t'<<r.images[j]<<':'<<r.poses[j]<<':'<<r.modifiers[j];order<<'\\n';}
''' + anchor)
  path.write_text(s)
  flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-include',stage/'tests/renderer130_stats.h',*['-I'+str(stage/'native-engine'/x) for x in ['','ui','web']]]
  commands=[['gcc','-O2','-c',stage/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],['g++',*flags,path,stage/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'trace130']]
  for i,cmd in enumerate(commands):
   r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True);(out/f'compile-{i}.log').write_text(r.stdout+r.stderr)
   if r.returncode:raise RuntimeError((r.stdout+r.stderr)[-5000:])
 if args.compile_only:return
 destination=out/'motion-flat-640x480';destination.mkdir(exist_ok=True)
 r=subprocess.run(list(map(str,[out/'trace130',args.data,args.map,args.pack,destination,640,480,'motion-flat'])),capture_output=True,text=True,timeout=300);(out/'run.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr,end='');r.check_returncode()
 print(json.dumps({'diagnosticOnly':True,'scope':'O0 full-renderer sprite depth/index/address/image order trace; no performance claims','trace':str(destination/'order.tsv')}))
if __name__=='__main__':main()
