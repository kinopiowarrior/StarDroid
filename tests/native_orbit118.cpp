// Native, ordinary-command gameplay checks for the original Dead Man's Orbit map.
// Any diagnostic state injection is confined to explicitly named fixture modes.
#define main retained_orbit_main89
#include "native_ums_integration89.cpp"
#undef main
#include "orbit_poker_oracle118.h"
#include <array>
#include <filesystem>
#include <map>
#include <tuple>

namespace orbit118 {
constexpr int GLOBAL=7, PHASE=100, WAVE=101, CLOCK=102, ACTIVE_COUNT=103;
constexpr int CARD=200,HOLD=205,RANK=210,REDRAWS=211,PREPARED=212,COMMITTED=213,ACTIVE=214;
constexpr int STAGE=219,INPUT_LOCK=222,PLAN=225;
const std::array<xy,4> tables={xy(768,768),xy(3328,768),xy(768,3328),xy(3328,3328)};
const std::array<xy,8> pads={xy(-256,-112),xy(-128,-112),xy(0,-112),xy(128,-112),xy(256,-112),xy(-224,112),xy(0,112),xy(224,112)};
enum pad {Hold0=0,Redraw=5,Play=6,Plan=7};
int checks=0;
std::string current_map;
void require(bool okay,const std::string& why){++checks;if(!okay)throw std::runtime_error(why);}
int dc(int owner,int unit){return int(g_campaign->deaths[owner][unit]);}
int wave(){return dc(GLOBAL,WAVE);}
std::array<int,5> hand(int owner){std::array<int,5> result;for(int i=0;i<5;++i)result[i]=dc(owner,CARD+i);return result;}
unsigned held(int owner){unsigned mask=0;for(int i=0;i<5;++i)if(dc(owner,HOLD+i))mask|=1u<<i;return mask;}
unit_t* dealer(int owner){
    for(auto* u:ptr(g_ui->st.player_units[owner]))if(!g_ui->unit_dying(u)&&g_ui->unit_is(u,UnitTypes::Terran_Civilian))return u;
    return nullptr;
}
unit_t* by_id(uint32_t id){for(int p=0;p<12;++p)for(auto*u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&g_ui->get_unit_id(u).raw_value==id)return u;return nullptr;}
std::string hud(int owner){
    std::string result;const auto& bytes=g_ui->st.eud95.text_bytes96[owner];
    for(int row=0;row<13;++row){for(int i=0;i<218&&bytes[row*218+i];++i)if(bytes[row*218+i]>=32)result+=char(bytes[row*218+i]);result+='\n';}
    return result;
}

struct commands {
    bool network=false;
    std::array<a_vector<uint8_t>,8> queued;
    int count=0;
    void move(int owner,unit_t* unit,xy target){
        require(unit&&unit->owner==owner,"Missing player-owned input unit");
        const uint32_t id=g_ui->get_unit_id(unit).raw_value;
        if(network){bw_cmd c(queued[owner]);c.select(&id,1);c.order(Orders::Move,target,0,false);}
        else {require(owner==g_ui->my_player,"Solo command for another owner");g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,target,0,false);}
        ++count;
    }
    void click(int owner,int action){require(action>=0&&action<8,"Invalid map control");move(owner,dealer(owner),tables[owner]+pads[action]);}
    void leave(int owner){require(network,"Leave fixture requires network");bw_cmd c(queued[owner]);c.player_leave(1);++count;}
    void advance(){
        if(network){
            if(g_ui->st.current_frame%4==0){
                std::array<std::vector<uint8_t>,8> batch;
                for(int p=0;p<8;++p){batch[p].assign(queued[p].begin(),queued[p].end());queued[p].clear();}
                net_apply_all(batch);
            }
            net_step();
        }else native_step();
    }
};

void open(const std::string& path,unsigned mask,int local,bool network,unsigned timing=2){
    require(mask&&!(mask&~15u)&&(mask&(1u<<local)),"Invalid human roster");
    close_game();open_archive(3,path);current_map=path;
    auto chk=read_asset(3,"staredit/scenario.chk");const auto own=owner_bytes89(chk,"OWNR"),side=owner_bytes89(chk,"SIDE");
    int races[8]{},controllers[8]{};
    for(int p=0;p<8;++p){races[p]=side[p]<3?side[p]:1;controllers[p]=p<4?((mask&(1u<<p))?1:0):((own[p]==5||own[p]==1)?2:0);}
    if(const char* selected=std::getenv("ORBIT118_TIMING"))timing=unsigned(std::atoi(selected));
    configured_init(1040,480,local,races,controllers,1,true,false,network,nullptr,false,false,true,nullptr,nullptr,__builtin_ctz(mask),timing,24,0);
    command(21,104,0,0,0);
    require(g_campaign&&!g_campaign->melee_ai&&g_ui->game_st.eud_enabled95,"Map must run as strict EUD UMS");
    require(g_ui->st.eud95.options109==0,"Error continuation must be disabled");
    require(g_ui->game_st.map_width==4096&&g_ui->game_st.map_height==4096,"Unexpected map dimensions");
    require(g_ui->rep.game_type==10,"Map was recorded as melee");
}

void healthy(){
    require(g_campaign->ai_error.empty(),"Map script error: "+g_campaign->ai_error);
    require(g_ui->st.eud95.recovered109==0,"Map used EUD error recovery");
    require(g_ui->eud96_graphics_fallbacks96==0,"Map used unsupported graphics fallback");
}

void select_dealer_view(int p){
    auto* u=dealer(p);require(u,"No Dealer for actual UI selection");
    g_ui->screen_pos=tables[p]-xy(int(g_ui->view_width)/2,int(g_ui->camera_height())/2);g_ui->clamp_viewport();
    const xy cursor=u->position-g_ui->screen_pos;
    openbw_mouse_move(cursor.x,cursor.y);openbw_mouse_button(1,1,cursor.x,cursor.y,1);openbw_mouse_button(0,1,cursor.x,cursor.y,1);
    openbw_render(g_ui->st.current_frame*42.0);
    require(openbw_selected_type()==15,"Ordinary pointer click did not select Dealer for UI capture");
}

void capture(const std::string& path,xy center,double zoom=1.0){
    g_ui->screen_pos=center-xy(int(g_ui->view_width)/2,int(g_ui->camera_height())/2);g_ui->clamp_viewport();
    const auto before=world89();openbw_render(g_ui->st.current_frame*42.0);
    require(world89()==before,"Read-only rendering changed simulation");
    const int width=openbw_framebuffer_width(),height=openbw_framebuffer_height();const auto* rgba=openbw_framebuffer();
    require(rgba&&width>0&&height>0,"Renderer did not produce pixels");
    std::ofstream out(path,std::ios::binary);require(out.good(),"Cannot create capture");out<<"P6\n"<<width<<' '<<height<<"\n255\n";
    for(int i=0;i<width*height;++i)out.write(reinterpret_cast<const char*>(rgba+4*i),3);
    require(out.good(),"Cannot write capture");std::cout<<"CAPTURE "<<path<<" frame="<<g_ui->st.current_frame<<'\n';
    std::ofstream text(path+".eud.txt");text<<text_query(16);require(text.good(),"Cannot write actual EUD text bridge output");
    std::ofstream meta(path+".json");
    meta<<"{\"frame\":"<<g_ui->st.current_frame<<",\"mapPath\":"<<json89(current_map)
        <<",\"player\":"<<g_ui->my_player<<",\"zoom\":"<<zoom
        <<",\"logicalWidth\":1040,\"logicalHeight\":480,\"worldWidth\":"<<width<<",\"worldHeight\":"<<height
        <<",\"cameraX\":"<<g_ui->screen_pos.x<<",\"cameraY\":"<<g_ui->screen_pos.y
        <<",\"center\":["<<center.x<<','<<center.y<<"],\"resources\":"<<json89(text_query(1))
        <<",\"timer\":"<<json89(text_query(7))<<",\"timerVisible\":"<<(g_campaign->timer_visible?"true":"false")
        <<",\"tileset\":"<<openbw_map_tileset()<<",\"nativeTexts\":{";
    bool comma=false;for(int id:{0,2,3,4,14}){if(comma)meta<<',';comma=true;meta<<json89(std::to_string(id))<<':'<<json89(text_query(id));}
    meta<<"},\"nativeValues\":{";comma=false;for(int id:{1,2,3,5,6,30,40}){if(comma)meta<<',';comma=true;meta<<json89(std::to_string(id))<<':'<<value_query(id,0);}meta<<",\"34\":"<<value_query(34,openbw_selected_type())<<"}}\n";
    require(meta.good(),"Cannot write capture metadata");
}

struct seat_bot {
    bool waiting=false,departed=false;
    int action=-1,issued=0,actions=0;
    std::array<int,5> previous_hand{};
    std::tuple<int,unsigned,int,int,int,int> previous{};
    std::tuple<int,unsigned,int,int,int,int> fingerprint(int owner) const {
        return {dc(owner,STAGE),held(owner),dc(owner,REDRAWS),dc(owner,PREPARED),dc(owner,COMMITTED),dc(owner,PLAN)};
    }
    void step(int owner,commands& input,int plan=0){
        if(!dc(owner,ACTIVE)||dc(GLOBAL,115)||g_ui->st.players[owner].controller!=player_t::controller_occupied)return;
        auto* unit=dealer(owner);require(unit,"Active player lost Dealer");
        const bool home=g_ui->xy_length(unit->position-tables[owner])<=8;
        if(waiting){
            if(!home)departed=true;
            if(fingerprint(owner)!=previous||(departed&&home)){waiting=false;departed=false;}
            else {require(g_ui->st.current_frame-issued<320,"Dealer control did not complete within320frames");return;}
        }
        if(!home||dc(owner,INPUT_LOCK)||dc(owner,STAGE)||dc(owner,COMMITTED))return;
        int next=-1;
        if(!dc(owner,PREPARED))next=Redraw;
        else {
            const auto cards=hand(owner);const auto expected=orbit_oracle118::evaluate(cards);
            require(dc(owner,RANK)==expected.category,"Map hand rank disagrees with independent oracle");
            const int redraws=dc(owner,REDRAWS),cost=redraws?4:2;
            const unsigned wanted=orbit_oracle118::holds(cards);
            if(redraws<(std::getenv("ORBIT118_MAX_REDRAWS")?std::atoi(std::getenv("ORBIT118_MAX_REDRAWS")):1)&&wanted!=31&&g_ui->st.current_minerals[owner]>=cost){
                const unsigned different=wanted^held(owner);
                if(different)next=__builtin_ctz(different);
                else next=Redraw;
            }else if(dc(owner,PLAN)!=plan)next=Plan;
            else next=Play;
        }
        if(next>=0){previous=fingerprint(owner);previous_hand=hand(owner);input.click(owner,next);waiting=true;departed=false;action=next;issued=g_ui->st.current_frame;++actions;}
    }
};

struct observation {
    int peak_units=0,peak_wave=0,deals=0,enemy_peak=0;
    std::array<int,4> commits{},last_committed{};
    std::array<std::tuple<int,int,std::array<int,5>>,4> last_hand{};
    std::array<bool,4> seen{};
    std::set<int> ranks_seen;
    void update(unsigned mask){
        peak_units=std::max(peak_units,all89());peak_wave=std::max(peak_wave,wave());
        int enemy=0;for(auto*u:ptr(g_ui->st.player_units[6]))if(!g_ui->unit_dying(u)&&!g_ui->ut_building(u))++enemy;enemy_peak=std::max(enemy_peak,enemy);
        for(int p=0;p<4;++p)if(mask&(1u<<p)){
            if(dc(p,COMMITTED)&&!last_committed[p])++commits[p];last_committed[p]=dc(p,COMMITTED);
            if(dc(p,PREPARED)&&dc(p,STAGE)==0){
                auto cards=hand(p);auto value=orbit_oracle118::evaluate(cards);require(dc(p,RANK)==value.category,"Observed map rank differs from independent poker");
                auto key=std::make_tuple(wave(),dc(p,REDRAWS),cards);
                if(!seen[p]||key!=last_hand[p]){++deals;seen[p]=true;last_hand[p]=key;ranks_seen.insert(value.category);
                    std::cout<<"HAND frame="<<g_ui->st.current_frame<<" owner="<<p<<" wave="<<wave()<<" redraw="<<dc(p,REDRAWS)<<" rank="<<value.category<<" cards=";
                    for(int c:cards)std::cout<<c<<',';std::cout<<'\n';
                }
            }
        }
    }
};

void inspect(const std::string& map,unsigned mask,int local,int frames,const std::string& output){
    const bool network=__builtin_popcount(mask)>1;open(map,mask,local,network);commands input;input.network=network;
    std::array<seat_bot,4> bots;observation seen;
    bool table_capture=false,battle_capture=false,held_capture=false;
    for(int i=0;i<frames&&!g_ui->outcome;++i){
        if(!network||g_ui->st.current_frame%4==0)for(int p=0;p<4;++p)if(mask&(1u<<p))bots[p].step(p,input,dc(GLOBAL,107)<=37&&g_ui->st.current_minerals[p]>=8?2:0);
        input.advance();seen.update(mask);
        if(dc(GLOBAL,110)&&dc(GLOBAL,PHASE)<=1&&dc(GLOBAL,CLOCK)>0){const int expected=std::max(0,(dc(GLOBAL,PHASE)==0?60:90)-dc(GLOBAL,CLOCK)/8);require(std::abs(g_campaign->countdown_ms/1000-expected)<=1,"Countdown differs from trigger phase clock");}
        if(!table_capture&&dc(local,PREPARED)&&dc(local,STAGE)==0){
            select_dealer_view(local);
            capture(output+"/table-start.ppm",tables[local]);
            openbw_resize(520,240);openbw_set_view_scale(2.0);command(21,52,0,0,0);
            capture(output+"/table-start-zoom2.ppm",tables[local],2.0);
            openbw_resize(1040,480);openbw_set_view_scale(1.0);command(21,104,0,0,0);
            table_capture=true;
        }
        if(!held_capture&&dc(local,PREPARED)&&dc(local,STAGE)==0&&held(local)){capture(output+"/table-held.ppm",tables[local]);held_capture=true;}
        if(!battle_capture&&seen.enemy_peak>0){
            capture(output+"/vault-battle.ppm",xy(2048,2048));
            openbw_resize(2080,960);openbw_set_view_scale(.5);command(21,208,0,0,0);
            capture(output+"/vault-battle-zoom-half.ppm",xy(2048,2048),.5);
            openbw_resize(1040,480);openbw_set_view_scale(1.0);command(21,104,0,0,0);battle_capture=true;
        }
        if(g_ui->st.current_frame%240==0){healthy();std::cout<<"STATE frame="<<g_ui->st.current_frame<<" phase="<<dc(GLOBAL,PHASE)<<" wave="<<wave()<<" clock="<<dc(GLOBAL,CLOCK)<<" active="<<dc(GLOBAL,ACTIVE_COUNT)<<" units="<<all89()<<" stage="<<dc(local,STAGE)<<" prepared="<<dc(local,PREPARED)<<" committed="<<dc(local,COMMITTED)<<" minerals="<<g_ui->st.current_minerals[local]<<" text="<<json89(hud(local))<<'\n';}
    }
    healthy();capture(output+"/table-final.ppm",tables[local]);capture(output+"/vault-final.ppm",xy(2048,2048));
    require(table_capture,"Never displayed a prepared poker hand");
    std::cout<<"RESULT {\"build\":118,\"engineVersion\":"<<native_replay::ENGINE<<",\"passed\":true,\"mode\":\"inspect\",\"frames\":"<<g_ui->st.current_frame<<",\"mask\":"<<mask<<",\"local\":"<<local<<",\"commands\":"<<input.count<<",\"hands\":"<<seen.deals<<",\"peakWave\":"<<seen.peak_wave<<",\"peakUnits\":"<<seen.peak_units<<",\"peakEnemies\":"<<seen.enemy_peak<<",\"outcome\":"<<g_ui->outcome<<",\"fullPlaythrough\":false}\n";
}
#include "orbit_cases118.h"
#include "orbit_economics118.h"
#include "orbit_scale118.h"
}

int main(int argc,char**argv){try{
    std::cout<<std::unitbuf;
    orbit118::require(argc==8,"Usage: CORE MAP MODE MASK LOCAL FRAMES OUTPUT");core89(argv[1]);
    const std::string mode=argv[3];const unsigned mask=unsigned(std::stoul(argv[4]));const int local=std::stoi(argv[5]),frames=std::stoi(argv[6]);
    std::filesystem::create_directories(argv[7]);
    if(mode=="inspect")orbit118::inspect(argv[2],mask,local,frames,argv[7]);
    else if(mode=="controls")orbit118::controls_case(argv[2],mask,local,argv[7]);
    else if(mode=="scale")orbit118::scale_case(argv[2]);
    else if(mode=="admission")orbit118::admission_case(argv[2]);
    else if(mode=="isolation")orbit118::isolation_case(argv[2]);
    else if(mode=="rewards")orbit118::rewards_case(argv[2]);
    else if(mode=="economics")orbit118::economics_case(argv[2]);
    else if(mode=="leave")orbit118::leave_case(argv[2]);
    else if(mode=="effects")orbit118::effects_case(argv[2]);
    else if(mode=="evaluate")orbit118::evaluate_case(argv[2],argv[7]);
    else if(mode=="win"||mode=="fold"||mode=="evacuate")orbit118::play_case(argv[2],mask,local,frames,argv[7],mode);
    else if(mode=="continuation")orbit118::continuation_case(argv[2],mask,local,argv[7]);
    else if(mode=="parity")orbit118::parity_case(argv[2],mask,frames);
    else throw std::runtime_error("Unknown Orbit test mode");
    return 0;
}catch(const std::exception&error){std::cerr<<"RESULT {\"build\":118,\"passed\":false,\"error\":"<<json89(error.what())<<"}\n";return 1;}}
