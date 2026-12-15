#pragma once
#include <fstream>
#include <filesystem>
#include <iostream>

// Shared only by the compatibility probes. The baseline and candidate are
// separate executables, each compiling its own real runtime and save codec.
static int compat_checks115=0;
static void require115(bool ok,const char* message){++compat_checks115;if(!ok)throw std::runtime_error(message);}
static uint64_t hash115(){bool was=net_active;net_active=true;auto h=net_hash();net_active=was;return h;}
static void core115(const std::string& path){open_archive(0,path+"/StarDat.mpq");open_archive(1,path+"/BrooDat.mpq");open_archive(2,path+"/patch_rt.mpq");}
static const char* label115(unsigned context){static const char* labels[]={"easy","normal","hard","original","normal_teams_options","ordinary_ums"};return labels[context];}
static unsigned options115(unsigned context){return context==4?15u:0u;}
static void setup115(unsigned context,const std::string& melee,const std::string& ums){
 close_game();bool scenario=context==5,team=context==4;
 open_archive(3,scenario?ums:melee);
 int races[]={1,1,1,1,1,1,1,1},controllers[]={1,2,0,0,0,0,0,0},teams[]={1,1,2,2,3,4,5,6};
 if(team){controllers[2]=controllers[3]=2;}
 if(scenario){controllers[1]=0;controllers[6]=2;races[0]=2;races[6]=2;}
 configured_init(640,480,0,races,controllers,context<4?context:1,true,false,false,
     teams,team,false,scenario,nullptr,nullptr,0,0,24,0,options115(context));
}
static std::vector<uint8_t> read115(const std::filesystem::path& file){
 std::ifstream in(file,std::ios::binary);require115(bool(in),"Missing exported baseline bytes");
 return {std::istreambuf_iterator<char>(in),{}};
}
static void write115(const std::filesystem::path& file,const std::vector<uint8_t>& bytes){
 std::ofstream out(file,std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());require115(bool(out),"Cannot write baseline bytes");
}
