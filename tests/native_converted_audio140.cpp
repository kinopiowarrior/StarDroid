// Original CASC Ogg music keeps legacy lookup names; decode and play the full payload.
#include "../native/audio.h"
#include <filesystem>
#include <fstream>
#include <iostream>
static void need(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int main(int argc,char**argv){try{
 need(argc==2,"Expected converted music directory");size_t files=0,samples=0,mixed=0;
 for(const auto& file:std::filesystem::directory_iterator(argv[1])){
  if(!file.is_regular_file()||file.path().extension()!=".wav")continue;
  std::ifstream in(file.path(),std::ios::binary);std::vector<uint8_t>bytes((std::istreambuf_iterator<char>(in)),{});
  need(bytes.size()>4&&!memcmp(bytes.data(),"OggS",4),"Expected Ogg data under legacy WAV name");
  auto clip=naudio::wav(bytes.data(),bytes.size());size_t frames=clip->pcm.size()/clip->channels;
  need(frames>2048&&std::any_of(clip->pcm.begin(),clip->pcm.end(),[](float v){return v!=0;}),"Missing or silent imported theme");
  naudio::play_clip(clip,63);
  for(size_t start:{size_t(0),frames/2,frames-2048}){
   naudio::voices[63].position=double(start);int16_t output[4096];naudio::mix(output,2048,clip->rate);
   for(int i=0;i<2048;++i)for(int ch=0;ch<2;++ch){float sample=clip->pcm[(start+i)*clip->channels+(ch?clip->channels-1:0)]*naudio::music;
    int16_t expected=int16_t(std::max(-1.f,std::min(.9999f,sample))*32767);
    need(output[2*i+ch]==expected,"Mixer output differs from the selected decoded samples");++mixed;}
  }
  need(!naudio::playing(63),"Music stayed active after the last verified sample");
  int16_t tail[2]={1,1};naudio::mix(tail,1,clip->rate);
  need(!tail[0] && !tail[1],"Extra sample after music ended");
  samples+=clip->pcm.size();++files;std::cout<<"AUDIO "<<file.path().filename().string()<<" rate="<<clip->rate<<" channels="<<clip->channels<<" frames="<<frames<<'\n';
 }
 need(files>=22,"Converted music inventory incomplete");naudio::clear();
 std::cout<<"RESULT {\"passed\":true,\"files\":"<<files<<",\"decodedSamples\":"<<samples<<",\"comparedMixerSamples\":"<<mixed<<"}\n";
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
