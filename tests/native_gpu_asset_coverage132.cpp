// Positive imported-image coverage and exclusion guards for opaque elision.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main
int main(int argc,char**argv){try{
 need(argc==2,"Usage: gpu_asset_coverage132 PACK");Gpu132Egl egl;palette.prepare(wpe.data());auto pack=hd::read_pack(argv[1]);unsigned assets=0;uint64_t ink=0;
 for(unsigned id:{0u,13u,36u,63u,122u,145u,228u,325u,348u,508u,527u,758u}){
  auto art=pack->get(id,0);need(art&&!art->poses.empty(),"Imported image absent");const auto&p=art->poses[0];need(!p.empty()&&p.width>0&&p.height>0,"Imported frame is empty");
  Frame blank(false,true,192,160,143);auto background=blank.output();Frame cpu(false,true,192,160,143);cpu.draw(p,80,60);auto expected=cpu.output();Frame accelerated(true,true,192,160,143);accelerated.draw(p,80,60);auto actual=accelerated.output();uint64_t changed=0;for(size_t i=0;i<actual.size();++i)changed+=actual[i]!=background[i];need(changed>0,"Imported image contributes no GPU pixels");ink+=changed;++assets;
  compare("nonempty-actual-image-"+std::to_string(id),expected,actual,0);std::cout<<"INK image="<<id<<" channels="<<changed<<'\n';
 }
 Fixture tile(64,false),partial(64,true),lit(64,false,true),stars(41,true);for(auto* f:{&tile,&partial,&lit}){f->pose.left=f->pose.top=0;for(auto&p:f->pixels)p.team=0;}
 hd::DrawOptions opaque;opaque.opaque_terrain=true;auto pending=[&](Frame&f){f.draw(stars.pose,34,25);for(int y=16;y<48;++y)f.write(32,y,32,uint8_t(y*3),true);};
 run("partial-alpha-is-not-opaque",[&](Frame&f){pending(f);f.draw(partial.pose,32,16);});
 run("cropped-width-does-not-elide",[&](Frame&f){pending(f);auto p=tile.pose;p.width=63;f.draw(p,32,16,opaque);});
 run("partial-opacity-does-not-elide",[&](Frame&f){pending(f);auto o=opaque;o.opacity=128;f.draw(tile.pose,32,16,o);});
 run("material-pose-does-not-elide",[&](Frame&f){pending(f);f.draw(lit.pose,32,16,opaque);});
 run("opaque-overwrites-pending-foreground-inside",[&](Frame&f){f.draw(stars.pose,34,25);for(int y=16;y<48;++y)f.write(32,y,32,uint8_t(y*7));f.draw(tile.pose,32,16,opaque);});
 gpu::release();std::cout<<"RESULT {\"passed\":"<<(failures?"false":"true")<<",\"checks\":"<<checks<<",\"cases\":"<<cases<<",\"nonemptyActualImages\":"<<assets<<",\"inkChannels\":"<<ink<<",\"realGLES\":true,\"hardwarePerformanceEvidence\":false}\n";return failures?1:0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
