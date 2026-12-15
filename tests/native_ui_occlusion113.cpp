// Actual input/update selection regression, using caller game data and CC0 maps.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
static_assert(native_replay::ENGINE==113,"Current test113 required");
static void render113(){openbw_render(g_ui->st.current_frame*42.0);}
static void mask113(double z){
    command(46,0,0,0,0);
    command(47,int(320/z),int(250/z),int(380/z),int(310/z));
    command(47,0,int(376/z),int(640/z),int(480/z));
}
static std::vector<unit_t*> units113(){std::vector<unit_t*> r;for(auto* u:ptr(g_ui->st.player_units[0]))if(g_ui->unit_is(u,UnitTypes::Terran_Marine))r.push_back(u);std::sort(r.begin(),r.end(),[](auto*a,auto*b){return a->position.y<b->position.y;});return r;}
static void box113(double z){
    command(0,int(100/z),int(100/z),0,0);command(1,1,1,int(100/z),int(100/z));render113();
    command(0,int(550/z),int(350/z),0,0);command(1,0,1,int(550/z),int(350/z));render113();
}
static void click113(unit_t* u,bool twice=false){auto p=u->sprite->position-g_ui->screen_pos;command(0,p.x,p.y,0,0);command(33,1,1,twice?2:1,0);command(33,0,1,twice?2:1,0);render113();}
static void expect113(const std::vector<unit_t*>& units,std::initializer_list<int> expected,const char* why){std::set<uint32_t> actual,want;for(auto id:g_ui->current_selection)actual.insert(id.raw_value);for(int i:expected)want.insert(g_ui->get_unit_id(units[i]).raw_value);if(actual!=want)std::cerr<<"Actual selection="<<actual.size()<<" expected="<<want.size()<<"\n";need89(actual==want,why);}
static void scenario113(const std::string& file,double zoom){
    close_game();open_archive(3,file);int races[8]={1},controllers[8]={1};configured_init(int(640/zoom),int(480/zoom),0,races,controllers,2,true,false,false,nullptr,false,false,true);
    openbw_set_view_scale(zoom);need89(g_ui->screen_width==int(640/zoom)&&g_ui->screen_height==int(480/zoom),"Native framebuffer dimensions differ from requested zoom");g_ui->screen_pos=xy();g_ui->clamp_viewport();for(int i=0;i<8;i++)native_step();render113();
    auto units=units113();need89(units.size()==4,"Occlusion fixture lacks four Marines");
    mask113(zoom);auto before=world_bytes89();auto stateHash=sync89();
    mask113(zoom);compare_world89(before,"HUD mask mutated simulation bytes");need89(sync89()==stateHash,"HUD mask changed lockstep hash");
    need89(g_ui->unit_under_ui113(units[1])&&g_ui->unit_under_ui113(units[3]),"Mask coordinate transform lost covered units");
    need89(!g_ui->unit_under_ui113(units[0])&&!g_ui->unit_under_ui113(units[2]),"Mask covered visible units");
    box113(zoom);expect113(units,{0,2},"Box selected covered unit between visible endpoints");
    click113(units[0],true);expect113(units,{0,2},"Desktop double-click selected covered same-type units");
    // Android same-type and near-radius paths also use the local mask.
    auto p=units[0]->sprite->position-g_ui->screen_pos;command(4,p.x,p.y,1,1);render113();expect113(units,{0,2},"Touch double-tap selected covered units");
    auto hidden=units[1]->sprite->position-g_ui->screen_pos;
    need89(g_ui->touch_selection_near(hidden.x+int(31/zoom),hidden.y,int(40/zoom),true)==nullptr,"Touch radius selected behind UI");
    need89(g_ui->select_get_unit_at(units[1]->position)==nullptr,"Direct native click hit covered unit");
    // Group recall deliberately retains authored/offscreen selection behavior.
    g_ui->current_selection_clear();for(auto*u:units)g_ui->current_selection_add(u);g_ui->assign_group(3);g_ui->current_selection_clear();g_ui->recall_group(3);expect113(units,{0,1,2,3},"HUD mask broke control group recall");
    // Removing the UI mask restores ordinary selection at exactly the same view.
    command(46,0,0,0,0);box113(zoom);expect113(units,{0,1,2},"Mask clear did not restore visible rectangle selection");
    auto replay=native_replay::save();need89(!replay.empty(),"Occlusion input replay missing");
    mask113(zoom);auto saved=save_game();command(46,0,0,0,0);restore_game(saved);mask113(zoom);units=units113();g_ui->screen_pos=xy();box113(zoom);expect113(units,{0,2},"Mask update after save restore lost filtering");
    native_replay::open(replay.data(),replay.size());command(46,0,0,0,0);command(47,10,20,30,40);need89(g_ui->selection_occlusion113.size()==1,"Replay inspection rejected local HUD mask");
    std::cout<<"PASS native UI mask zoom="<<zoom<<" box/desktopdouble/touchdouble/near/direct/group/save/localhash\n";
}
int main(int argc,char**argv){try{std::cout<<std::unitbuf;need89(argc==3,"DATA FIXTURES");core89(argv[1]);for(auto p:{std::pair<const char*,double>{"0.5",.5},{"1",1},{"2",2},{"3",3}})scenario113(std::string(argv[2])+"/ui-occlusion113-"+p.first+".scx",p.second);
    std::cout<<"RESULT {\"build\":113,\"passed\":true,\"checks\":"<<checks89<<",\"zooms\":[0.5,1,2,3]}\n";return 0;
}catch(const std::exception&e){std::cerr<<"RESULT {\"build\":113,\"passed\":false,\"error\":"<<json89(e.what())<<"}\n";return 1;}}
