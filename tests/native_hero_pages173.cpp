// Actual unchanged Poker Defense maps. Controlled token fixtures are explicitly
// seeded for exhaustive shop tests; the ordinary-start High Templar case is not.
#define main retained_shop_ums173_main
#include "native_ums_integration89.cpp"
#undef main
#include <array>
#include <map>

struct recipe173 {int page,hero;std::array<int,5> tokens;}; // Ghost, Ling, Drone, Zealot, DT
static const int token_types173[]={100,37,41,77,74};
static const recipe173 recipes173[]={
 {0,8,{1,0,0,1,1}}, {0,10,{0,0,2,0,1}}, {0,104,{1,2,0,0,0}},
 {0,19,{1,2,0,0,0}}, {0,5,{1,0,2,0,0}}, {0,3,{1,0,0,0,2}},
 {1,20,{1,1,1,0,0}}, {1,28,{0,1,0,0,2}}, {1,58,{0,0,1,2,0}},
 {2,53,{2,0,1,0,0}}, {2,102,{0,1,0,0,2}}, {2,103,{1,1,0,1,0}},
 {2,43,{1,0,2,0,0}}, {2,44,{0,2,0,0,1}}, {2,62,{1,0,0,1,1}},
 {3,78,{2,1,0,0,0}}, {3,76,{0,0,0,1,2}}, {3,79,{0,1,1,1,0}},
 {3,75,{1,0,1,0,1}}, {3,88,{2,0,0,0,1}}, {3,72,{1,0,0,2,0}},
 {3,71,{0,0,2,0,1}}, {3,60,{1,1,0,0,1}}
};
static void init173(const char*path){
 close_game();open_archive(3,path);auto chk=read_asset(3,"staredit/scenario.chk");
 auto own=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");int races[8]{},controllers[8]{};
 for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;controllers[p]=(own[p]==6||own[p]==2)?(p==0?1:0):(own[p]==5||own[p]==1?2:0);}
 configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,2,24,2);
 for(int f=0;f<600;++f)native_step();
 need89(g_campaign&&g_ui->game_st.eud_enabled95&&!g_campaign->melee_ai&&!(g_ui->st.eud95.options109&1u),"Requires strict modern UMS");
}
static unit_t* mixer173(){for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&unsigned(u->unit_type->id)==153)return u;return nullptr;}
static void select173(){auto&c=*g_campaign;auto*u=mixer173();need89(u,"Missing Hero Mixer");c.clear_pending();c.menu=0;c.current_selection_clear();c.current_selection_add(u);c.on_selection(false);c.refresh_card();}
static int button173(int hero){auto&c=*g_campaign;c.refresh_card();for(int i=0;i<int(c.card.size());++i)if(c.card[i].act==play_ui::C_TRAIN&&int(c.card[i].ut)==hero)return i;throw std::runtime_error("Missing authored purchase");}
static native_window::event_t event173(int index){auto&c=*g_campaign;native_window::event_t e{};e.type=native_window::event_t::type_command_button;e.command_index=index;e.command_token=c.command_token(c.card[index]);return e;}
static void click173(int index){auto e=event173(index);need89(g_campaign->handle_game_input(e),"Exact command event rejected");}
static void next173(){auto&c=*g_campaign;c.refresh_card();int i=-1;for(int j=0;j<int(c.card.size());++j)if(c.card[j].act==play_ui::C_EUD_MENU95&&c.card[j].enabled)i=j;need89(i>=0,"Missing page button");const auto world=world89();auto n=c.outgoing.size();click173(i);need89(world89()==world&&c.outgoing.size()==n,"Page navigation changed world or sent game order");}
static std::array<int,5> tokens173(){std::array<int,5> a{};for(int i=0;i<5;++i)for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&int(u->unit_type->id)==token_types173[i]&&u->position.x>=2528&&u->position.x<=2944&&u->position.y>=3168&&u->position.y<=3392)++a[i];return a;}
static void fund173(const recipe173&r){auto&c=*g_campaign;auto counts=tokens173();for(int i=0;i<5;++i)for(int j=counts[i];j<r.tokens[i];++j)need89(c.trigger_create_unit(c.get_unit_type(UnitTypes(token_types173[i])),xy(2784+i*20,3264+j*20),0),"Cannot seed controlled quest token");for(int f=0;f<24;++f)native_step();}
static int heroes173(int type){int n=0;auto&c=*g_campaign;for(auto*u:ptr(c.st.player_units[0]))if(!c.unit_dying(u)&&int(u->unit_type->id)==type&&c.u_completed(u)&&!c.us_hidden(u))++n;return n;}
static void purchase173(const recipe173&r,bool funded){
 if(funded)fund173(r);select173();for(int p=0;p<r.page;++p)next173();auto&c=*g_campaign;int i=button173(r.hero);
 if(!c.card[i].enabled){std::cout<<"DISABLED hero="<<r.hero<<" tokens=";for(auto n:tokens173())std::cout<<n<<",";std::cout<<"\n";for(auto*u:ptr(c.st.player_units[0]))if(!c.unit_dying(u))std::cout<<"UNIT type="<<unsigned(u->unit_type->id)<<" pos="<<u->position.x<<","<<u->position.y<<" complete="<<c.u_completed(u)<<" hidden="<<c.us_hidden(u)<<"\n";}need89(c.card[i].enabled,"Funded purchase remains disabled");const auto before=tokens173();const int heroes=heroes173(r.hero);auto outgoing=c.outgoing.size();
 click173(i);need89(c.outgoing.size()>outgoing,"Purchase emitted no game order");
 for(int f=0;f<120;++f)native_step();auto after=tokens173();
 std::cout<<"PURCHASE hero="<<r.hero<<" page="<<r.page<<" controlledTokens="<<funded<<" before=";for(auto n:before)std::cout<<n<<",";std::cout<<" after=";for(auto n:after)std::cout<<n<<",";std::cout<<" heroCount="<<heroes<<"->"<<heroes173(r.hero)<<"\n";
 need89(heroes173(r.hero)==heroes+1,"Purchase did not grant exactly one requested hero");
 for(int t=0;t<5;++t)need89(before[t]-after[t]==r.tokens[t],"Purchase spent incorrect quest token quantity");
 need89(c.st.eud95.recovered109==0,"Purchase used unsupported-operation recovery");
 save_roundtrip89();
}
int main(int argc,char**argv){std::cout<<std::unitbuf;try{
 need89(argc==3,"Usage CORE ORIGINAL_MAP");core89(argv[1]);init173(argv[2]);auto baseline=save_game();select173();auto&c=*g_campaign;
 // The old Java route sends this shared key and hits the disabled first purchase.
 int oldmenu=c.menu;const auto before=world89();need89(c.run_command('m'),"Missing duplicate M shortcut");need89(c.menu==oldmenu&&world89()==before,"Baseline duplicate-hotkey reproduction changed");
 const int expected[]={1239,1238,1240,1153};for(int loop=0;loop<3;++loop)for(int m:expected){next173();need89(c.menu==m,"Wrong page reached");}
 // A saved row from one page must not be applied to a different page.
 auto stale=event173(button173(8));next173();auto n=c.outgoing.size();auto unchanged=world89();c.handle_game_input(stale);need89(c.outgoing.size()==n&&world89()==unchanged,"Stale page token accepted");
 restore_game(baseline);select173();int disabled=button173(8);need89(!g_campaign->card[disabled].enabled,"Unfunded Blaze unexpectedly enabled");auto n0=g_campaign->outgoing.size();auto w0=world89();click173(disabled);need89(g_campaign->outgoing.size()==n0&&world89()==w0,"Unfunded purchase changed simulation");
 restore_game(baseline);purchase173(recipes173[17],false);
 int passed=0;for(const auto&r:recipes173){restore_game(baseline);purchase173(r,true);++passed;}
 std::cout<<"RESULT {\"validationPassed\":true,\"checks\":"<<checks89<<",\"pages\":4,\"pageCycles\":3,\"controlledPurchases\":"<<passed<<",\"ordinaryStartingTokenPurchases\":1,\"exactTokenCosts\":true,\"saveRoundtrips\":24,\"stalePageRejected\":true,\"unfundedPurchaseRejected\":true,\"strict\":true,\"recoveredOperations\":0,\"fullPlaythrough\":false}\n";return 0;
 }catch(const std::exception&e){std::cout<<"RESULT {\"validationPassed\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
