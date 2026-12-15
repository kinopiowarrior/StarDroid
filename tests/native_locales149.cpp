// Actual native lookup, unit sound cache and PCM mixer. Caller-owned audio is
// placed in synthetic locale folders to distinguish routing, not translations.
#include "../native/runtime.cpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace bwgame;
namespace fs=std::filesystem;
static int checks=0,mixed=0;
static void need(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
static a_vector<uint8_t> disk(const fs::path& path){
 std::ifstream in(path,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};
}
static void write(const fs::path& path,const a_vector<uint8_t>& bytes){
 fs::create_directories(path.parent_path());std::ofstream out(path,std::ios::binary);
 out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());need(bool(out),"Cannot create private locale fixture");
}
static a_vector<uint8_t> resource(const std::string& path){a_vector<uint8_t> out;load_scenario_resource101(out,path.c_str());return out;}
static std::shared_ptr<naudio::Clip> unit_voice(int id){
 for(size_t i=0;i<g_ui->sound_channels.size();++i){naudio::stop(i);g_ui->sound_channels[i].playing=false;}
 g_ui->last_played_sound[id]=g_ui->clock.now()-std::chrono::seconds(2);
 g_ui->play_sound(id,{},nullptr,false);
 for(size_t i=0;i<g_ui->sound_channels.size();++i)if(naudio::voices[i].clip)return naudio::voices[i].clip;
 return {};
}
static void mix_voice(const std::shared_ptr<naudio::Clip>& voice,const a_vector<uint8_t>& expected){
 auto original=naudio::wav(expected.data(),expected.size());
 need(voice&&voice->pcm==original->pcm&&voice->rate==original->rate,"Wrong localized PCM reached native unit voice");
 std::vector<int16_t> output(4096);
 for(auto& channel:naudio::voices)if(channel.clip==voice)channel.position=original->pcm.size()/original->channels/3;
 naudio::mix(output.data(),2048,48000);
 need(std::any_of(output.begin(),output.end(),[](int16_t v){return v!=0;}),"Localized voice is silent in native mixer");++mixed;
}
int main(int argc,char** argv){try{
 need(argc==8,"Usage: native_locales149 STAR BROOD PATCH MAP ROOT WAV OGG");
 open_archive(0,argv[1]);open_archive(1,argv[2]);open_archive(2,argv[3]);open_archive(3,argv[4]);
 int races[8]={1,1,1,1,1,1,1,1},slots[8]={1,2,0,0,0,0,0,0};
 configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,true);
 need(g_ui&&g_campaign&&g_mission,"Native UMS fixture failed to initialize");
 const int id=g_ui->get_unit_type(UnitTypes::Terran_Marine)->first_what_sound;
 const std::string path=content_languages149::audio_path((std::string("sound/")+g_ui->sound_filenames[id].c_str()).c_str());
 const auto base=resource(path),wav=disk(argv[6]),ogg=disk(argv[7]);
 need(!base.empty()&&!wav.empty()&&!ogg.empty()&&base!=wav,"Caller-owned fixture sounds must be distinct");
 const fs::path root=fs::absolute(argv[5]);fs::create_directories(root);
 const auto ru=root/"locales/ruru/assets"/path;
 const auto en=root/"locales/enus/assets/sd"/path;
 write(ru,wav);write(en,base);
 const auto checksum=sim_checksum(g_ui->st);
 const auto stat=read_asset(-1,"rez/stat_txt.tbl"),units=read_asset(-1,"arr/units.dat");

 set_content_languages149(root.string(),{"enus"},{"ruru","enus"});
 need(resource(path)==wav&&read_asset(-1,path)==wav,"Selected locale does not reach runtime and menu sound consumers");
 need(read_asset(0,path)==base,"Explicit archive read was redirected");
 mix_voice(unit_voice(id),wav);
 const auto revision=g_mission_sound_revision102;
 set_content_languages149(root.string(),{"enus"},{"ruru","enus"});
 need(g_mission_sound_revision102==revision,"Unchanged language configuration invalidates caches");
 set_content_languages149(root.string(),{"ruru"},{"enus"});
 need(g_mission_sound_revision102>revision&&!g_ui->has_loaded_sound[id],"Language switch retained decoded sound cache");
 mix_voice(unit_voice(id),base);
 need(resource(path)==base,"Text language incorrectly determines audio language");
 set_content_languages149(root.string(),{"enus"},{"xxxx","ruru","enus"});
 need(resource(path)==wav,"Unavailable selected locale did not fall back to available language");
 fs::remove(ru);
 need(resource(path)==base,"Missing selected sound did not fall back to English");
 fs::remove(en);
 need(resource(path)==base,"Missing all localized sounds did not fall back to original MPQ");

 // Full installed locale identifiers share one route; these are controlled
 // routing fixtures, not a claim to possess all translated retail audio.
 const char* tags[]={"enus","ruru","dede","eses","esmx","frfr","itit","plpl","ptbr","kokr","jajp","zhcn","zhtw"};
 for(const auto* tag:tags){
  const auto file=root/"locales"/tag/"assets/sd"/path;write(file,wav);
  set_content_languages149(root.string(),{"enus"},{tag});need(resource(path)==wav,"Locale-specific route rejected a canonical tag");fs::remove(file);
 }
 write(ru,wav);
 auto alternate=ru;alternate.replace_extension(".ogg");fs::remove(ru);write(alternate,ogg);
 set_content_languages149(root.string(),{"enus"},{"ruru","enus"});
 need(resource(path)==ogg,"WAV logical name did not resolve modern localized Ogg file");
 mix_voice(unit_voice(id),ogg);
 fs::remove(alternate);write(ru,ogg);
 set_content_languages149(root.string(),{"enus"},{"ruru"});
 need(resource(path)==ogg,"Ogg payload behind WAV filename not retained");
 mix_voice(unit_voice(id),ogg);
 write(ru,a_vector<uint8_t>{1,2,3,4});
 need(resource(path)==base,"Invalid audio header prevented base fallback");
 write(ru,wav);

 // A map owns its recordings even when a localized stock file has that name.
 const auto embedded=read_asset(3,"sound/misc/locale149.wav");
 write(root/"locales/ruru/assets/sound/misc/locale149.wav",wav);
 need(!embedded.empty()&&embedded!=wav,"Embedded map recording fixture missing");
 need(resource("sound/misc/locale149.wav")==embedded&&read_asset(-1,"sound/misc/locale149.wav")==embedded,"Locale overlay replaced authored map audio");

 fs::remove(root/"locales/ruru/assets/sound/misc/locale149.wav");
 need(resource("sound/misc/locale149.wav")==embedded && read_asset(-1,"sound/misc/locale149.wav")==embedded,
      "Custom recording disappeared when no matching loose file existed");

 // Exercise actual native EUD virtual archive ordering with current map
 // metadata. Reordering resources must not insert a hidden locale archive.
 auto oldArchive=g_ui->st.game->eud_archive95;
 g_ui->st.game->eud_archive95=eud_archive95::build_reader(g_mission->file,g_mission->mpq.archive_offset);
 auto& e=g_ui->st.eud95;
 e.archive_links101=eud_archive_list101::make_links({{2,1,3,0}});e.archive_changed101=true;
 need(resource(path)==base&&read_asset(-1,path)==base,"Locale overlay bypassed explicit EUD archive order");
 e.archive_links101={};e.archive_changed101=false;g_ui->st.game->eud_archive95=oldArchive;
 need(resource(path)==wav,"Restoring normal archive order did not restore locale overlay");

 for(const auto* forbidden:{"arr/units.dat","scripts/aiscript.bin","rez/stat_txt.tbl","font/font10.fnt","sound/../../arr/units.wav","sound/./voice.wav","/sound/voice.wav","sound//voice.wav","sound/c:/voice.wav","sound/voice.dat"}){
  a_vector<uint8_t> output{9};need(!content_languages149::read_audio(forbidden,output)&&output==a_vector<uint8_t>{9},"Locale lookup escaped presentation-only path boundary");
 }
 need(read_asset(-1,"rez/stat_txt.tbl")==stat&&read_asset(-1,"arr/units.dat")==units,"Local preferences changed core or EUD string table bytes");
 set_content_languages149(root.string(),{"../../"},{"../x","ruru","ruru","ENUS"});
 need(content_languages149::selected.media==std::vector<std::string>({"ruru","enus"}),"Locale tags are unsafe or not canonical/deduplicated");
 set_content_languages149("",{},{});
 need(resource(path)==base&&content_languages149::selected.media.empty(),"Disabling imported locale data retained an old source");
 need(sim_checksum(g_ui->st)==checksum,"Presentation locale preferences changed simulation state");
 close_game();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"mixedVoices\":"<<mixed<<",\"localeRoutes\":13}\n";
 return 0;
}catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<'\n';return 1;}}
