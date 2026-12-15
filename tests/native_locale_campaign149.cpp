// Consumer boundary for a production-converted localized campaign bundle.
#include "../native/runtime.cpp"
#include <fstream>
#include <iostream>
using namespace bwgame;
static int checks=0;
static void need(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
static std::string normalized(const char* text){
 std::string out=text;for(char& c:out){if(c=='\\')c='/';if(c>='A'&&c<='Z')c+=32;}return out;
}
static std::vector<uint8_t> file(const char* path){std::ifstream in(path,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};}
int main(int argc,char** argv){try{
 need(argc==8,"Usage: native_locale_campaign149 CORE BASE_MAP LOCALIZED_MAP CODE LOGICAL_VOICE EXPECTED_VOICE GENERATION");
 std::string core=argv[1];
 open_archive(0,core+"/STARDAT.MPQ");open_archive(1,core+"/BROODAT.MPQ");open_archive(2,core+"/patch_rt.mpq");
 const int code=std::stoi(argv[4]);const auto name=normalized(argv[5]);const auto expected=file(argv[6]);
 need(!expected.empty(),"Localized recording fixture is empty");
 a_vector<uint8_t> baseline;
 for(int pass=0;pass<2;++pass){
  close_game();open_archive(3,argv[2+pass]);
  // Measure the archive baseline independently of installed loose overlays.
  // The second pass deliberately checks the actual projected archive, which
  // must also work when the loose files are unavailable.
  set_content_languages149("",{},{});
  openbw_init_campaign(640,480,code);
  need(g_campaign&&g_campaign->presentation_mission==code&&!g_campaign->use_map_settings,"Wrong campaign mode or mission");
  const auto checksum=sim_checksum(g_ui->st);
  int index=0;
  for(size_t i=0;i<g_ui->game_st.map_strings.size();++i){
   const auto text=normalized(g_ui->game_st.map_strings[i].c_str());
   if(text==name||normalized((g_campaign_prefix+g_ui->game_st.map_strings[i]).c_str())==name){index=int(i+1);break;}
  }
  need(index>0,"Campaign CHK does not refer to fixture recording");
  const auto& bytes=mission_sound(index);
  need(!bytes.empty(),"Native campaign sound lookup returned no bytes");
  if(!pass){baseline=bytes;need(!std::equal(bytes.begin(),bytes.end(),expected.begin(),expected.end()),"Fixture did not replace the original recording");}
  else {
   need(std::equal(bytes.begin(),bytes.end(),expected.begin(),expected.end()),"Native campaign reader did not use localized embedded recording");
   auto decoded=naudio::wav(expected.data(),expected.size());
   need(optional_audio102::voice(index)==optional_audio102::duration(decoded),"Localized campaign voice duration differs");
   auto playing=naudio::voices[62].clip;
   need(playing&&playing->rate==decoded->rate&&playing->pcm==decoded->pcm,"Wrong campaign voice PCM reached channel62");
   naudio::voices[62].position=decoded->pcm.size()/decoded->channels/3;
   std::vector<int16_t> mixed(4096);naudio::mix(mixed.data(),2048,48000);
   need(std::any_of(mixed.begin(),mixed.end(),[](int16_t sample){return sample!=0;}),"Localized campaign voice was silent in mixer");
  }
  need(sim_checksum(g_ui->st)==checksum,"Localized campaign audio playback changed simulation state");
 }
 close_game();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"campaign\":"<<code<<",\"voicesMixed\":1}\n";
 return 0;
}catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}}
