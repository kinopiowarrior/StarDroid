#!/usr/bin/env python3
"""Private full-renderer snapshots, deterministic fallback traces and host CPU timing."""
from pathlib import Path
import argparse, hashlib, json, os, re, shutil, subprocess, time
ROOT=Path(__file__).resolve().parents[1]


def sha(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  for block in iter(lambda:f.read(1<<20),b''):h.update(block)
 return h.hexdigest()


def function_end(text,start):
 at=text.index('{',start);depth=1;at+=1
 # Target functions contain no brace literals or multiline comments with braces.
 while depth:
  if text[at]=='{':depth+=1
  elif text[at]=='}':depth-=1
  at+=1
 return at


def instrument(stage):
 path=stage/'native/remastered/runtime.h';text=path.read_text()
 material='std::shared_ptr<const Sprite> get(unsigned id,size_t frame=0,bool want_material=true) const {' in text
 needle='std::shared_ptr<const Sprite> get(unsigned id,size_t frame=0'+(',bool want_material=true' if material else '')+') const {'
 assert text.count(needle)==1,'Pack::get changed; review trace adapter'
 call='id,frame,want_material' if material else 'id,frame'
 original='unsigned id,size_t frame,bool want_material' if material else 'unsigned id,size_t frame'
 text=text.replace(needle,needle+"\n        ++regression130::counters.sprite_gets;\n        auto result=get130_original("+call+");\n        if(!result)++regression130::counters.sprite_nulls;\n        return result;\n    }\n    std::shared_ptr<const Sprite> get130_original("+original+") const {")
 path.write_text(text)
 path=stage/'native/remastered/terrain.h';text=path.read_text();needle='const Cached* get(size_t id, bool creep) {';assert text.count(needle)==1
 text=text.replace(needle,'''const Cached* get(size_t id, bool creep) {
        ++regression130::counters.terrain_gets;auto result=get130_original(id,creep);
        if(!result)++regression130::counters.terrain_nulls;return result;
    }
    const Cached* get130_original(size_t id, bool creep) {''');path.write_text(text)
 path=stage/'native/remastered/compositor.h';text=path.read_text()
 needle='if (used == blocks.size()) {';assert text.count(needle)==1
 text=text.replace(needle,needle+' regression130::maybe_fail_detail_growth(used,blocks.capacity());')
 text=text.replace('catch (const std::bad_alloc&) {','catch (const std::bad_alloc&) { ++regression130::counters.detail_bad_alloc;')
 signature='''bool draw(const Pose& pose, int cx, int cy, bool flip, const uint8_t* tint,
              const Palette& palette, const uint8_t* wpe, uint8_t* indexed, bool shadow = false,
              DrawOptions options = {}) {'''
 assert text.count(signature)==1,'DetailPlane::draw changed; review trace adapter'
 text=text.replace(signature,signature+'''
        ++regression130::counters.detail_draws;bool was_active=active();
        bool result=draw130_original(pose,cx,cy,flip,tint,palette,wpe,indexed,shadow,options);
        if(!result)++regression130::counters.detail_failures;
        if(was_active&&!active())++regression130::counters.detail_drops;
        return result;
    }
    bool draw130_original(const Pose& pose, int cx, int cy, bool flip, const uint8_t* tint,
              const Palette& palette, const uint8_t* wpe, uint8_t* indexed, bool shadow,
              DrawOptions options) {''');path.write_text(text)
 path=stage/'native-engine/ui/ui.h';text=path.read_text()
 signature='''bool draw_hd2_image(const image_t* image, uint8_t* data, size_t pitch, size_t player_color,
                        const fog_appearance* observed, bool cloak_shimmer = false) {'''
 assert text.count(signature)==1,'draw_hd2_image changed; review trace adapter'
 wrapper=signature+'''
        namespace hd2=stardroid::remastered::live;auto& trace=regression130::counters;++trace.image_requests;
        const bool result=draw_hd2_image130_original(image,data,pitch,player_color,observed,cloak_shimmer);
        if(result){++trace.image_hd;return true;}
        const unsigned id=unsigned(image->image_type->id);const auto pack=std::atomic_load(&hd2::active_pack);
        if(!hd2_palette.ready||!pack){++trace.image_classic_mode;return false;}
        if(game_st.eud_enabled95||use_new_images||image->iscript_state.raw_mode98||(image->flags&image_t::flag_hidden)||
           (observed&&!observed->type)||id>=hd2::body_count||image->grp!=global_st.image_grp[id]||
           image->modifier==11||image->modifier==15||image->modifier>17){++trace.image_intentional;return false;}
        const auto& expected=hd2::bodies[id];
        if(image->grp->width!=expected.grp_width||image->grp->height!=expected.grp_height||image->grp->frames.size()!=expected.frames||image->frame_index>=expected.frames||
           (image->modifier==13&&uint8_t(image->modifier_data1)>=img.selection_colors.size()/8)){++trace.image_intentional;return false;}
        auto center=get_image_center_map_position(image)-screen_pos;
        if(image->flags&image_t::flag_y_frozen){const auto& f=image->grp->frame_at105(image->frame_index);center.y=image->frozen_y_value-int(f.offset.y-image->grp->height/2)-screen_pos.y;}
        int margin=int(std::max(expected.grp_width,expected.grp_height))*2+64;
        if(center.x < -margin||center.y < -margin||center.x>int(screen_width)+margin||center.y>int(screen_height)+margin){++trace.image_offscreen;return false;}
        if(pack->source[id]<0){++trace.image_missing_asset;return false;}
        ++trace.image_transient_fallback;return false;
    }
    bool draw_hd2_image130_original(const image_t* image, uint8_t* data, size_t pitch, size_t player_color,
                        const fog_appearance* observed, bool cloak_shimmer) {'''
 text=text.replace(signature,wrapper);path.write_text(text)


def run(command,path,timeout=900):
 before=time.monotonic();p=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=timeout)
 path.write_text(p.stdout+p.stderr)
 if p.returncode:raise RuntimeError(str(command[0])+' failed: '+(p.stdout+p.stderr)[-5000:])
 return p.stdout,time.monotonic()-before


def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['source','data','pack','output']:p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--label',required=True);p.add_argument('--compile-only',action='store_true');p.add_argument('--run-only',action='store_true');p.add_argument('--scenarios',default='paused:640:480,motion:640:480,motion-flat:640:480,paused:1664:768,motion:1664:768,jungle:640:480,jungle:3200:960,fault:640:480')
 args=p.parse_args();source=args.source.resolve();out=args.output.resolve();assert not out.is_relative_to(ROOT) and not out.is_relative_to(source);out.mkdir(parents=True,exist_ok=True);stage=out/'source';build=out/'build';build.mkdir(exist_ok=True)
 tracked=[f for folder in ['native','native-engine','vendor'] for f in (source/folder).rglob('*') if f.is_file() and f.suffix in ['.h','.cpp','.c']]
 tracked+=[source/'app/build.gradle',source/'scripts/prepare_native.py',source/'app/src/main/assets/native/weave.scx']
 binding=lambda:{str(f.relative_to(source)):sha(f) for f in sorted(set(tracked))}
 if not args.run_only:
  before=binding();test_before={str(f.relative_to(ROOT)):sha(f) for f in [Path(__file__),ROOT/'tests/native_hd2_regression130.cpp',ROOT/'tests/renderer130_stats.h']}
  if stage.exists():shutil.rmtree(stage)
  for folder in ['native','native-engine','vendor']:shutil.copytree(source/folder,stage/folder)
  (stage/'tests').mkdir();shutil.copy2(ROOT/'tests/native_hd2_regression130.cpp',stage/'tests/native_hd2_regression130.cpp');shutil.copy2(ROOT/'tests/renderer130_stats.h',stage/'tests/renderer130_stats.h')
  instrument(stage)
  run(['gcc','-O2','-c',stage/'vendor/libsmacker/smacker.c','-o',build/'smacker.o'],build/'compile-smacker.log')
  flags=['-std=c++17','-O2','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-include',stage/'tests/renderer130_stats.h',*['-I'+str(stage/'native-engine'/d) for d in ['','ui','web']]]
  _,seconds=run([os.environ.get('CXX','g++'),*flags,stage/'tests/native_hd2_regression130.cpp',stage/'native/generated/wasm_backend.cpp',build/'smacker.o','-o',build/'renderer130'],build/'compile-renderer.log')
  assert before==binding(),'Source changed while taking/compiling snapshot; retry after owner freeze'
  assert test_before=={name:sha(ROOT/name) for name in test_before},'Harness changed during compile'
  meta={'label':args.label,'sourceSha256':before,'testSha256':test_before,'compiler':subprocess.check_output([os.environ.get('CXX','g++'),'--version'],text=True).splitlines()[0],'flags':list(map(str,flags)),'compileSeconds':seconds,'executableSha256':sha(build/'renderer130'),'instrumentedSourceSha256':{str(f.relative_to(stage)):sha(f) for f in [stage/'native/remastered/runtime.h',stage/'native/remastered/terrain.h',stage/'native/remastered/compositor.h',stage/'native-engine/ui/ui.h']}}
  (out/'build.json').write_text(json.dumps(meta,indent=2)+'\n')
 if args.compile_only:return
 meta=json.loads((out/'build.json').read_text());assert meta['executableSha256']==sha(build/'renderer130')
 inputs={str(f.relative_to(args.data)):sha(f) for f in args.data.glob('*.mpq')}
 assets={str(f.relative_to(args.pack)):sha(f) for f in args.pack.rglob('*') if f.is_file()}
 results=[]
 for spec in args.scenarios.split(','):
  mode,w,h=spec.split(':');destination=out/(mode+'-'+w+'x'+h);destination.mkdir(exist_ok=True)
  text,seconds=run([build/'renderer130',args.data,source/'app/src/main/assets/native/weave.scx',args.pack,destination,w,h,mode],destination/'run.log')
  result=json.loads(next(line[7:] for line in text.splitlines() if line.startswith('RESULT ')));result['wallSeconds']=seconds;result['captures']={f.name:sha(f) for f in sorted(destination.glob('*.ppm'))};result['frameTraceSha256']=sha(destination/'frames.jsonl');results.append(result);print(args.label,mode,w,h,'mean',result['meanDrawMs'],'p95',result['p95DrawMs'],'fallback',result['warmCounters']['imageTransientFallback'],flush=True)
 assert inputs=={str(f.relative_to(args.data)):sha(f) for f in args.data.glob('*.mpq')},'Classic inputs changed'
 assert assets=={str(f.relative_to(args.pack)):sha(f) for f in args.pack.rglob('*') if f.is_file()},'HD generation changed'
 report={**meta,'passed':True,'classicSha256':inputs,'assetSha256':assets,'scenarios':results,'scope':'Actual host software full renderer with caller-owned game assets, identical scene and manually bounded camera sequence. Private source instrumentation counts HD versus intentional/missing/transient fallback, cache requests and detail-plane loss. Timings measure host CPU draw calls only, not Android FPS. The fault scenario explicitly injects one allocation failure; it is not evidence of a spontaneous failure on a phone.'}
 (out/'results.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
