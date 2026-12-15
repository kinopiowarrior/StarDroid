// Native Medic card, campaign research, and actual command-target regressions.
#define main medic122_baseline_main
#include "native_ums_integration89.cpp"
#undef main
static const play_ui::cmd_t* spell122(TechTypes tech) {
 for(const auto& c:g_ui->card)if(c.act==play_ui::C_SPELL&&c.tech==tech)return &c;
 return nullptr;
}
static void wire122(const std::string& output,const std::string& name) {
 std::ofstream f(output+"/"+name+".tsv",std::ios::binary);
 need89(f.good(),"Cannot write card fixture");f<<g_ui->card_text;
}
int main(int argc,char**argv){try{
 need89(argc==4,"Usage: medic122 CORE_DATA CAMPAIGN_DATA OUTPUT");
 core89(argv[1]);open_archive(3,std::string(argv[2])+"/BroodWar.mpq");openbw_init_campaign(640,480,407);
 need89(g_campaign&&g_ui->my_player==2,"Patriot's Blood did not initialize for player 3");
 // This mission transfers the opening squad via triggers; create a Medic
 // fixture under the untouched player-3 scenario rules instead of skipping
 // its cinematic or changing ownership/research to make a test card.
 auto* medic=g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_Medic),xy(256,256),g_ui->my_player);
 need89(medic!=nullptr,"Cannot create Medic under mission rules");
 g_ui->current_selection.clear();g_ui->current_selection.push_back(g_ui->get_unit_id(medic));g_ui->menu=0;g_ui->refresh_card();
 const auto flare=TechTypes::Optical_Flare,restore=TechTypes::Restoration,heal=TechTypes::Healing;
 std::cout<<"MISSION restorationAvailable="<<int(g_ui->game_st.tech_available[2][restore])<<" restorationResearched="<<int(g_ui->st.tech_researched[2][restore])
  <<" flareAvailable="<<int(g_ui->game_st.tech_available[2][flare])<<" flareResearched="<<int(g_ui->st.tech_researched[2][flare])<<"\n";
 need89(spell122(heal)&&spell122(heal)->key=='a',"Heal lacks its original A hotkey");
 need89(spell122(restore)&&spell122(restore)->enabled,"Mission Restoration should be available and researched");
 need89(!g_ui->game_st.tech_available[2][flare]&&!g_ui->st.tech_researched[2][flare]&&!spell122(flare),"Patriot's Blood unexpectedly enables Optical Flare");
 wire122(argv[3],"patriots-blood");
 // Preserve fixed slots across every allowed/researched combination. A map
 // can forbid the ability even if its researched byte is set.
 game_load_functions rules(g_ui->st);
 for(unsigned flags=0;flags<16;++flags){
  rules.game_st.tech_available[2][restore]=bool(flags&1);g_ui->st.tech_researched[2][restore]=bool(flags&2);
  rules.game_st.tech_available[2][flare]=bool(flags&4);g_ui->st.tech_researched[2][flare]=bool(flags&8);
  medic->energy=0_fp8;auto before=world89();g_ui->refresh_card();need89(before==world89(),"Card refresh changed simulation");
  for(auto tech:{restore,flare}){
   bool visible=g_ui->game_st.tech_available[2][tech];auto* c=spell122(tech);
   need89(bool(c)==visible,"Medic spell visibility differs from scenario permissions");
   if(c)need89(c->enabled==g_ui->st.tech_researched[2][tech],"Medic spell tint incorrectly depends on energy or ignores research");
  }
  need89(spell122(heal)&&spell122(heal)->key=='a',"Research change moved Heal off A");
  wire122(argv[3],"state-"+std::to_string(flags));
 }
 need89(g_ui->get_tech_type(restore)->icon==366,"Restoration research icon was changed");
 medic->energy=fp8::integer(200);g_ui->refresh_card();
 for(auto item:{std::make_pair('a',Orders::HealMove),std::make_pair('r',Orders::CastRestoration),std::make_pair('f',Orders::CastOpticalFlare)}){
  g_ui->targeting=false;need89(g_ui->run_command(item.first),"Medic hotkey not accepted");
  need89(g_ui->targeting&&g_ui->pending_spell_order==item.second,"Medic hotkey targets wrong ability");
 }
 // An armed mixed selection retains Attack on A; the ordinary collision
 // resolver must still give Heal a distinct working key.
 auto* marine=g_ui->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_Marine),xy(320,256),2);
 need89(marine!=nullptr,"Cannot create mixed-selection Marine");
 g_ui->targeting=false;g_ui->current_selection.push_back(g_ui->get_unit_id(marine));g_ui->refresh_card();
 std::set<char> keys;bool attack=false;
 for(const auto& c:g_ui->card){if(c.key)need89(keys.insert(c.key).second,"Mixed selection has colliding hotkeys");if(c.act==play_ui::C_ATTACK){attack=true;need89(c.key=='a',"Mixed selection lost Attack hotkey");}}
 need89(attack&&spell122(heal)&&spell122(heal)->key!='a',"Mixed Medic card did not resolve Attack/Heal collision");
 char mixedHeal=spell122(heal)->key;
 need89(g_ui->run_command(mixedHeal)&&g_ui->targeting&&g_ui->pending_spell_order==Orders::HealMove,"Mixed-selection Heal key targets wrong command");
 std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks89<<",\"mission\":\"expterran07\",\"opticalFlareAvailable\":false,\"opticalFlareResearched\":false,\"restorationResearched\":true,\"stateCards\":16}\n";
 close_game();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
