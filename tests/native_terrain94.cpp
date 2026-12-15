#include "bwgame.h"
#include <fstream>
#include <iostream>
#include <map>
using namespace bwgame;
static int checks=0;
static void need(bool value,const char* text){++checks;if(!value)throw std::runtime_error(text);}
static a_vector<uint8_t> file(const char* path){std::ifstream f(path,std::ios::binary);return a_vector<uint8_t>((std::istreambuf_iterator<char>(f)),std::istreambuf_iterator<char>());}
static uint64_t geometry(state_functions& f){uint64_t h=14695981039346656037ULL;for(size_t i=0;i<f.game_st.gfx_tiles.size();i++){h=(h^f.st.tiles[i].flags)*1099511628211ULL;auto& flags=f.game_st.vf4.at(f.st.tiles_mega_tile_index.at(i)&0x7fff).flags;for(auto v:flags)h=(h^v)*1099511628211ULL;}return h;}
int main(int argc,char** argv){try{
 need(argc==5,"Usage CORE MAP MODERN_CV5 MODERN_VF4");data_loading::mpq_file<> archive{a_string(argv[2])};a_vector<uint8_t> raw;archive(raw,"staredit/scenario.chk");auto cv=file(argv[3]),vf=file(argv[4]);need(cv.size()==106444&&vf.size()==273664,"Unexpected modern reference data");
 game_player legacy((const char*)argv[1]);auto& f=legacy.funcs();auto originalCv=f.global_st.tileset_cv5[7],originalVf=f.global_st.tileset_vf4[7];game_load_functions load(legacy.st());load.setup_info.create_no_units=true;load.load_map_data(raw.data(),raw.size(),{},false);
 need(f.game_st.terrain_compat94_available&&f.game_st.terrain_compat94_used,"Legacy ramp compatibility missing");need(f.global_st.tileset_cv5[7]==originalCv&&f.global_st.tileset_vf4[7]==originalVf,"Global legacy data changed");need(f.is_reachable({466,1072},{656,1072}),"First-wave entrance remains blocked");
 std::map<int,int> counts;
 for(size_t i=0;i<f.game_st.gfx_tiles.size();i++){
  auto t=f.game_st.gfx_tiles[i];auto resolved=f.resolve_terrain_tile(t);int piece=terrain_compat94::find(t.raw_value);auto mega=f.st.tiles_mega_tile_index.at(i)&0x7fff;
  if(piece>=0){counts[t.raw_value]++;need(resolved.group_index()==1494,"Known ramp did not resolve");need(mega==5232+piece,"Known ramp used wrong collision tile");need((f.st.tiles[i].flags&tile_t::flag_unbuildable)!=0,"Ramp became buildable");size_t off=t.group_index()*52+20+t.subtile_index()*2;int refMega=cv[off]|cv[off+1]<<8;need((cv[t.group_index()*52+2]|cv[t.group_index()*52+3]<<8)==128,"Reference CV5 mismatch");for(int j=0;j<16;j++){int expected=vf[refMega*32+j*2]|vf[refMega*32+j*2+1]<<8;need(f.game_st.vf4.at(mega).flags[j]==expected,"Ramp collision/elevation/marked-ramp differs from official VF4");xy p(int(i%256)*32+(j%4)*8+4,int(i/256)*32+(j/4)*8+4);need(f.get_ground_height_at(p)==((expected&4)?2:(expected&2)?1:0),"Ramp sight height differs");}}
  else need(resolved.raw_value==t.raw_value,"An existing tile changed");
 }
 need(counts==std::map<int,int>{{29687,180},{30145,84},{30388,96},{30883,84},{31122,96},{15953,666}},"Not all 1206 authored ramp entries were checked");
 need(f.game_st.terrain_compat94_modern_map,"Actual map lacks modern terrain marker");legacy.st().game->terrain_compat94_modern_map=false;need(f.resolve_terrain_tile(tile_id(15953)).raw_value==15953,"Classic null tile gained modern geometry without a marker");legacy.st().game->terrain_compat94_modern_map=true;
 need(f.resolve_terrain_tile(tile_id(29686)).raw_value==0,"Unknown neighboring ramp gained guessed compatibility");need(f.resolve_terrain_tile(tile_id(1494,0)).raw_value==0,"Authored tile accessed internal synthetic group");auto first=f.game_st.gfx_tiles[0];legacy.st().game->gfx_tiles[0]=tile_id(29686);need(f.get_ground_height_at({4,4})==0,"Invalid tile ground height must fall back safely");legacy.st().game->gfx_tiles[0]=first;
 auto original=data_loading::data_files_directory(argv[1]);game_player modern([&](a_vector<uint8_t>& out,const a_string& name){if(name=="Tileset/Twilight.cv5")out=cv;else if(name=="Tileset/Twilight.vf4")out=vf;else original(out,name);});game_load_functions modernLoad(modern.st());modernLoad.setup_info.create_no_units=true;modernLoad.load_map_data(raw.data(),raw.size(),{},false);auto& mf=modern.funcs();need(!mf.game_st.terrain_compat94_available&&!mf.game_st.terrain_compat94_used,"Original modern tiles must take precedence");need(geometry(f)==geometry(mf),"Full map geometry differs from official modern data");for(size_t i=0;i<f.game_st.gfx_tiles.size();i++)need(f.game_st.gfx_tiles[i].raw_value==mf.game_st.gfx_tiles[i].raw_value,"Authored raw terrain changed");need(mf.is_reachable({466,1072},{656,1072}),"Modern reference path not reachable");
 std::cout<<"RESULT {\"checks\":"<<checks<<",\"mappedEntries\":1206,\"uniqueTiles\":6,\"wholeMapGeometryParity\":true,\"reachable\":true,\"geometryHash\":"<<geometry(f)<<"}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
