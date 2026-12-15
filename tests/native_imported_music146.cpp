// Caller-owned audio stays outside the source tree. This is the runtime MPQ/audio path.
#include "data_loading.h"
#include "../native/audio.h"
#include <filesystem>
#include <fstream>
#include <iostream>

static size_t checks=0;
static void need(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
static std::vector<uint8_t> bytes(const std::filesystem::path& path){
 std::ifstream in(path,std::ios::binary);need(bool(in),"Missing original music");
 return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)),{});
}
int main(int argc,char** argv){try{
 need(argc==3||argc==4,"Expected music directory and imported cache");
 const bool baseline=argc==4;size_t tracks=0,failed=0,samples=0,mixed=0,deviceSamples=0,compressed=0;
 bwgame::data_loading::mpq_file<> archive(argv[2]);
 std::vector<std::filesystem::path> paths;
 for(const auto& path:std::filesystem::directory_iterator(argv[1]))
  if(path.is_regular_file()&&path.path().extension()==".wav")paths.push_back(path.path());
 std::sort(paths.begin(),paths.end());
 for(const auto& path:paths){
  const std::string name="music/"+path.filename().string();
  auto expected=bytes(path);bwgame::a_vector<uint8_t> imported;
  auto* h=archive.mpq.find_hash_table_entry(name.c_str());need(h!=nullptr,"Missing music hash");
  auto block=archive.mpq.block_table.at(h->block_index);
  need(block.flags&0x01000000,"Installation fixture did not retain SINGLE_UNIT");
  compressed+=(block.flags&0x200)!=0;
  try{archive(imported,name.c_str());}catch(const std::exception& e){
   if(!baseline)throw;
   ++failed;std::cout<<"BASELINE "<<name<<" "<<e.what()<<'\n';continue;
  }
  need(imported.size()==expected.size()&&std::equal(imported.begin(),imported.end(),expected.begin()),"Bundling/cache/native extraction altered music");
  if(baseline)continue;
  auto clip=naudio::wav(imported.data(),imported.size());size_t frames=clip->pcm.size()/clip->channels;
  need(frames>2048,"Music decoded too short");
  need(std::any_of(clip->pcm.begin(),clip->pcm.end(),[](float v){return v!=0;}),"Music decoded to silence");
  naudio::clear();naudio::paused=false;naudio::music=.65f;naudio::play_clip(clip,63);
  for(size_t start:{size_t(0),frames/2,frames-2048}){
   naudio::voices[63].position=double(start);int16_t output[4096];naudio::mix(output,2048,clip->rate);
   for(size_t i=0;i<2048;++i)for(int ch=0;ch<2;++ch){
    float value=clip->pcm[(start+i)*clip->channels+(ch?clip->channels-1:0)]*naudio::music;
    need(output[2*i+ch]==int16_t(std::max(-1.f,std::min(.9999f,value))*32767),"Music mixer emitted wrong sample");++mixed;
   }
  }
  // NativeAudio feeds 1024 stereo frames per buffer to a 48 kHz AudioTrack.
  // Exercise that output rate too, including resampling of 32/44.1 kHz input.
  const size_t deviceStart=frames/2;naudio::voices[63].position=double(deviceStart);
  int16_t deviceOutput[2048];naudio::mix(deviceOutput,1024,48000);
  need(std::abs(naudio::voices[63].position-(deviceStart+1024.*clip->rate/48000.))<.0001,"Device-rate music position drifted");
  for(int ch=0;ch<2;++ch){
   float value=clip->pcm[deviceStart*clip->channels+(ch?clip->channels-1:0)]*naudio::music;
   need(deviceOutput[ch]==int16_t(std::max(-1.f,std::min(.9999f,value))*32767),"Device-rate output began at wrong music sample");
  }
  deviceSamples+=2048;
  int16_t output[128];naudio::voices[63].position=frames/2;double position=naudio::voices[63].position;
  naudio::paused=true;naudio::mix(output,64,clip->rate);
  need(naudio::voices[63].position==position&&std::all_of(output,output+128,[](int16_t v){return v==0;}),"Paused music advanced or sounded");
  naudio::paused=false;naudio::music=0;naudio::mix(output,64,clip->rate);
  need(std::all_of(output,output+128,[](int16_t v){return v==0;}),"Muted music sounded");
  naudio::music=.65f;naudio::voices[63].position=frames-1;naudio::voices[63].loop=true;naudio::mix(output,4,clip->rate);
  need(naudio::playing(63)&&naudio::voices[63].position==3,"Menu music failed to loop");
  naudio::voices[63].loop=false;naudio::voices[63].position=frames-1;naudio::mix(output,1,clip->rate);
  need(naudio::playing(63),"Music ended before last sample");naudio::mix(output,1,clip->rate);
  need(!naudio::playing(63),"Music did not finish at EOF");
  samples+=clip->pcm.size();++tracks;
  std::cout<<"TRACK "<<path.filename().string()<<" rate="<<clip->rate<<" channels="<<clip->channels<<" frames="<<frames<<'\n';
 }
 need(paths.size()==22,"Expected all22 music tracks");
 if(baseline)need(failed>0&&compressed>0,"Baseline did not reproduce missing music");
 else need(tracks==22,"Some imported tracks did not play");
 naudio::clear();
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"tracks\":"<<tracks<<",\"compressedTracks\":"<<compressed<<",\"baselineFailures\":"<<failed<<",\"decodedSamples\":"<<samples<<",\"comparedMixerSamples\":"<<mixed<<",\"deviceOutputRate\":48000,\"deviceOutputSamples\":"<<deviceSamples<<"}\n";
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
