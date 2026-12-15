// Real runtime campaign initialization from converted core and prepared mission bundles.
#include "../native/runtime.cpp"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace bwgame;
int main(int argc,char**argv){try{
  if(argc!=3)throw std::runtime_error("Usage: campaign-launch146 CONVERTED_CORE CAMPAIGNS_TSV");
  std::string core=argv[1];open_archive(0,core+"/STARDAT.MPQ");open_archive(1,core+"/BROODAT.MPQ");open_archive(2,core+"/patch_rt.mpq");
  std::ifstream list(argv[2]);if(!list)throw std::runtime_error("Missing campaigns list");
  std::string line;unsigned missions=0,bw=0,frames=0,rendered=0,sounds=0;uint64_t sound_bytes=0;
  while(std::getline(list,line)) {
    std::istringstream row(line);int code;std::string path;row>>code;row.get();std::getline(row,path);
    close_game();open_archive(3,path);openbw_init_campaign(640,480,code);
    if(!g_campaign||g_campaign->presentation_mission!=code||!openbw_campaign_chk_len())throw std::runtime_error("Wrong campaign initialization");
    if(g_campaign->use_map_settings||g_campaign->melee_ai||g_campaign->network_scenario)throw std::runtime_error("Wrong campaign mode");
    // Resolve every authored recording present in this imported mission through
    // the same string-index path used by briefings and trigger transmissions.
    for(size_t index=0;index<g_ui->game_st.map_strings.size();++index) {
      const auto& name=g_ui->game_st.map_strings[index];a_string lower=name;
      for(char& c:lower)c=std::tolower(static_cast<unsigned char>(c));
      if(lower.size()<4||lower.substr(lower.size()-4)!=".wav")continue;
      if(!g_mission->mpq.file_exists(g_campaign_prefix+name)&&!g_mission->mpq.file_exists(name))continue;
      const auto& sound=mission_sound(int(index+1));
      if(sound.empty())throw std::runtime_error("Imported campaign recording failed runtime resolution");
      ++sounds;sound_bytes+=sound.size();
    }
    // Tick the actual runtime, including mission unit/resource/script reads.
    const int first_frame=openbw_frame();
    for(int i=0;i<3;i++){native_step();++frames;}
    if(openbw_frame()!=first_frame+3)throw std::runtime_error("Campaign simulation did not advance three frames");
    render_world_pixels(nullptr,0,0,0,126.0);
    if(!openbw_framebuffer()||openbw_framebuffer_width()!=640||openbw_framebuffer_height()!=480)throw std::runtime_error("Missing campaign frame");
    ++rendered;
    ++missions;bw+=code>=300;
    std::cout<<"PASS mission "<<code<<" frame="<<openbw_frame()<<" chk="<<openbw_campaign_chk_len()<<'\n';
  }
  if(missions!=64||bw!=33||!sounds)throw std::runtime_error("Incomplete campaign coverage");
  std::cout<<"RESULT {\"passed\":true,\"campaigns\":"<<missions<<",\"broodWar\":"<<bw<<",\"frames\":"<<frames<<",\"rendered\":"<<rendered<<",\"recordings\":"<<sounds<<",\"recordingBytes\":"<<sound_bytes<<"}\n";
  close_game();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
