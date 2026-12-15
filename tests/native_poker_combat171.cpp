// Bounded real-command combat on caller-owned, unchanged Poker Defense7.1.7.
// No resource edits, forged trigger state, invulnerability or recovery mode.
#define main retained_ums_combat171_main
#include "native_ums_integration89.cpp"
#undef main
#include <algorithm>

static std::string text171(){std::string out;const auto& b=g_ui->st.eud95.text_bytes96[0];for(unsigned r=0;r<13;++r){const auto*p=b.data()+r*218;for(unsigned i=0;i<218&&p[i];++i)if(p[i]>=32)out+=char(p[i]);out+='\n';}return out;}
static void init171(const char*path){close_game();open_archive(3,path);auto chk=read_asset(3,"staredit/scenario.chk");auto own=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;controllers[p]=(own[p]==6||own[p]==2)?(p==0?1:0):(own[p]==5||own[p]==1?2:0);}configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,2,24,2);need89(g_campaign&&g_ui->game_st.eud_enabled95&&!g_campaign->melee_ai&&g_ui->st.eud_fields171&&!(g_ui->st.eud95.options109&1u),"Strict modern UMS/counter capability required");}
static unsigned cards171(){unsigned n=0;auto&c=*g_campaign;for(auto*u:ptr(c.st.player_units[0]))if(!c.unit_dying(u)&&unsigned(u->unit_type->id)==61&&u->position.y==1520&&u->position.x>=1504&&u->position.x<=1888)++n;return n;}
static unit_t* card171(){for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&unsigned(u->unit_type->id)==61&&u->position==xy(1504,1520))return u;return nullptr;}
static unit_t* selector171(){for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&unsigned(u->unit_type->id)==130&&u->position.x==1968&&u->position.y>=1400&&u->position.y<=1600)return u;return nullptr;}
static std::vector<unit_t*> defenders171(){auto&c=*g_campaign;std::vector<unit_t*> a;for(auto*u:ptr(c.st.player_units[0]))if(!c.unit_dying(u)&&unsigned(u->unit_type->id)==16&&u->position.x<1400&&u->position.y<1300)a.push_back(u);return a;}
static void command171(unit_t*u,play_ui::cmd_act action,xy target=xy()){
 auto&c=*g_campaign;need89(u,"Missing map command unit");c.clear_pending();c.menu=0;c.current_selection_clear();c.current_selection_add(u);c.on_selection(false);c.card.clear();need89(c.custom_card95(u),"Missing authored command card");int pick=-1;for(size_t i=0;i<c.card.size();++i)if(c.card[i].act==action&&c.card[i].enabled){pick=int(i);break;}need89(pick>=0,"Missing enabled authored action");
 std::cout<<"COMMAND frame="<<c.st.current_frame<<" type="<<unsigned(u->unit_type->id)<<" position="<<u->position.x<<","<<u->position.y<<" action="<<action<<" target="<<target.x<<","<<target.y<<"\n";
 need89(c.run_command(pick,0),"Authored action rejected");if(action==play_ui::C_MOVE||action==play_ui::C_ATTACK)need89(c.targeting,"Targeted action failed to enter targeting");if(c.targeting)c.issue_target(target);need89(!c.outgoing.empty(),"Action emitted no native packet");
}
static unsigned attack171(){auto&c=*g_campaign;auto army=defenders171();for(auto*u:army){unit_t*target=nullptr;int best=100000;for(int p=1;p<8;++p)if(!c.st.alliances[0][p])for(auto*v:ptr(c.st.player_units[p]))if(!c.unit_dying(v)&&!c.ut_building(v)&&v->position.x<1400&&v->position.y<1300&&!c.unit_hidden_by_fog(v)){int d=std::abs(v->position.x-u->position.x)+std::abs(v->position.y-u->position.y);if(d<best){best=d;target=v;}}// Ordinary ground attack towards the authored lane; unit targeting uses only visible enemies.
 command171(u,play_ui::C_ATTACK,target?target->position:xy(736,432));}return unsigned(army.size());}
static int lives171(const std::string&s){auto p=s.find("Lives: ");if(p==std::string::npos)return -1;return std::atoi(s.c_str()+p+7);}
static void status171(){auto&c=*g_campaign;std::cout<<"STATE frame="<<c.st.current_frame<<" cards="<<cards171()<<" kills="<<c.kills[0][230]<<" broodlingKills="<<c.kills[0][40]<<"\nTEXT "<<json89(text171())<<"\n";for(auto*u:defenders171()){auto*w=c.unit_ground_weapon(u);std::cout<<"DEFENDER position="<<u->position.x<<","<<u->position.y<<" order="<<unsigned(u->order_type->id)<<" range="<<(w?w->max_range:-1)<<" damage="<<(w?c.weapon_damage_amount(w,0).integer_part():0)<<"\n";}}
int main(int argc,char**argv){std::cout<<std::unitbuf;try{need89(argc==3,"Usage CORE ORIGINAL_MAP");core89(argv[1]);init171(argv[2]);const int initial_kills=g_campaign->kills[0][230],initial_broodlings=g_campaign->kills[0][40];int phase=0,command_frame=0;unsigned redraws=0,accepted=0,attacks=0;bool round2=false;int first_wave_frame=-1;
 for(int f=0;f<2400&&!g_ui->outcome;++f){native_step();const int frame=g_ui->st.current_frame;auto text=text171();round2=round2||text.find("| Round: 2\n")!=std::string::npos;
  if(frame>=600&&phase==0&&cards171()==5&&selector171()){command171(card171(),play_ui::C_HOLD);command_frame=frame;phase=1;}
  else if(phase==1&&frame==command_frame+20){need89(cards171()==4,"Redraw did not consume exactly one control");++redraws;auto*u=selector171();need89(u,"Redraw lost selector");command171(u,play_ui::C_MOVE,u->position-xy(0,32));phase=2;}
  else if(phase==2&&frame==command_frame+80){need89(cards171()==0&&!selector171()&&text.find("Poker:")!=std::string::npos,"Accept did not evaluate/consume the hand");++accepted;phase=0;if(accepted==1)need89(defenders171().size()==2,"First hand did not grant two actual Ghost rewards");}
  if(frame>=720&&frame%240==0)attacks+=attack171();
  if(first_wave_frame<0&&g_campaign->kills[0][40]-initial_broodlings>=30)first_wave_frame=frame;
  if(frame==600||frame==900||frame==1200||frame==1800||frame==2400)status171();
 }
 const auto&c=*g_campaign;const int kills=c.kills[0][230]-initial_kills,broodlings=c.kills[0][40]-initial_broodlings,lives=lives171(text171());
 need89(redraws>=2&&accepted>=2&&round2,"Second real poker hand/round not reached");need89(attacks>=2&&kills>=30&&broodlings>=30,"Ordinary reward-unit commands did not clear first wave");need89(c.st.eud95.recovered109==0&&!(c.st.eud95.options109&1u),"Unsupported operation was recovered");need89(c.st.current_frame==2400||g_ui->outcome,"Bounded run ended prematurely");
 std::cout<<"RESULT {\"validationPassed\":true,\"fullPlaythrough\":false,\"mode\":\"combat\",\"mapVersion\":\"7.1.7\",\"frames\":"<<c.st.current_frame<<",\"outcome\":"<<g_ui->outcome<<",\"strict\":true,\"recoveredOperations\":0,\"ordinaryCommandInput\":true,\"redrawnCards\":"<<redraws<<",\"acceptedHands\":"<<accepted<<",\"attackCommands\":"<<attacks<<",\"nativeKills\":"<<kills<<",\"firstWaveBroodlingKills\":"<<broodlings<<",\"firstWaveClearedFrame\":"<<first_wave_frame<<",\"round2\":true,\"lives\":"<<lives<<"}\n";return 0;
 }catch(const std::exception&e){std::cout<<"RESULT {\"validationPassed\":false,\"fullPlaythrough\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
