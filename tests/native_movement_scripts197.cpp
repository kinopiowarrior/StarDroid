// Reference cases for movement, script scheduling and animation. Run with Classic game data.
#define main hard_ai193_main
#include "native_hard_ai193.cpp"
#undef main

static int failures = 0;
static void check(const char* area,const char* label,bool condition) {
    std::cout << (condition ? "PASS " : "FAIL ") << area << " " << label << std::endl;
    failures += !condition;
}

static void formation(const std::string& map) {
    setup(map,1);
    auto* first=add(U::Zerg_Drone,0,{200,200});
    auto* second=add(U::Zerg_Drone,0,{264,200});
    auto& st=g_ui->st;
    action_state actions;
    action_functions commands(st,actions);
    actions.selection[0].push_back(first);
    actions.selection[0].push_back(second);
    auto sample=[&](xy goal) {
        action_functions::group_move_t group{};
        commands.calc_group_move(group,0,goal,true);
        return std::make_pair(commands.get_group_move_pos(first,goal,group),
                              commands.get_group_move_pos(second,goal,group));
    };
    const auto random=st.total_random_counts;
    const xy goal{600,500};
    auto pos=sample(goal);
    check("35","tight rigid translation",pos.first==xy{568,500} && pos.second==xy{632,500});
    g_ui->move_unit(second,{400,200});
    pos=sample({300,200});
    check("35","inside compression",pos.first==xy{268,200} && pos.second==xy{332,200});
    check("35","spread ground formation",sample(goal).first==goal);
    first->pathing_flags &= ~1; second->pathing_flags &= ~1;
    pos=sample(goal);
    check("35","spread airborne collision class",pos.first==xy{500,500} && pos.second==xy{700,500});
    second->order_type=g_ui->get_order_type(O::Die); second->order_state=1;
    const xy corner{int(st.game->map_width)-1,int(st.game->map_height)-1};
    const auto& size=first->unit_type->dimensions.to;
    check("35","dead member and map edge",sample(corner).first==corner-xy{size.x,size.y+32});
    check("35","preview preserves unit and RNG",first->position==xy{200,200} && st.total_random_counts==random);
}
static void slide(const std::string& map) {
    setup(map,1);
    auto* u=add(U::Zerg_Drone,0,{480,480});
    const xy start=u->position;
    auto reset=[&] {
        if(u->path) g_ui->free_path(u);
        u->path=g_ui->new_path();
        u->path->state_flags=0;
        u->move_target={start+xy{100,0},nullptr};
        u->next_movement_waypoint=u->move_target.pos;
        u->movement_flags=0;
        g_ui->u_unset_status_flag(u,unit_t::status_flag_collision);
        u->pathing_collision_counter=0;
    };
    state_functions::execute_movement_struct movement{};
    const int speeds[]={768,512,511,257,256,128}, reduced[]={384,256,256,256,256,128};
    bool speed_ok=true;
    for (int i=0;i<6;++i) {
        reset(); u->flingy_movement_type=0;u->next_velocity_direction=64_dir;
        u->path->last_collision_speed=fp8::from_raw(speeds[i]);
        speed_ok &= g_ui->movement_UM_SlidePrep(u,movement) && u->movement_state==movement_states::UM_SlideFree &&
            u->next_speed.raw_value==reduced[i] && u->velocity.x.raw_value==reduced[i] && u->velocity.y.raw_value==0;
    }
    check("35","six slide speeds and inertial velocity",speed_ok);
    for(bool arrived:{false,true}) {
        reset();auto* path=u->path;
        if(arrived)u->move_target.pos=start;
        g_ui->set_current_velocity_direction(u,64_dir);
        g_ui->set_next_speed(u,fp8::from_raw(700));
        bool advanced=g_ui->movement_UM_ForceMoveFree(u,movement);
        bool correct=arrived ? !advanced && u->movement_state==movement_states::UM_AtMoveTarget && u->path==path && u->velocity.x.raw_value==700 :
            advanced && u->movement_state==movement_states::UM_TurnAndStart && !u->path && u->velocity.x.raw_value==0 && &g_ui->st.free_paths.front()==path;
        check("35",arrived?"arrived escape retains path":"forced escape releases path",correct && u->pathing_collision_counter==1);
    }
    for(int age:{149,150}) {
        reset();u->flingy_movement_type=0;u->flingy_top_speed=0_fp8;u->current_speed=0_fp8;
        g_ui->set_next_speed(u,0_fp8);u->pathing_collision_counter=255;
        u->path->creation_frame=g_ui->st.current_frame-age;
        g_ui->movement_UM_SlideFree(u,movement);
        check("35",age==149?"young path retained":"old path restarts",u->pathing_collision_counter==255 &&
            u->position==start && u->movement_state==(age==149?movement_states::UM_FollowPath:movement_states::UM_TurnAndStart));
    }
}
static void path_order(const std::string& map) {
    setup(map,1);
    auto* unit=add(U::Terran_Marine,0,{384,512});
    auto* obstacle=add(U::Terran_Supply_Depot,0,{544,512});
    const auto bounds=g_ui->unit_sprite_inner_bounding_box(obstacle);
    const xy target{704,512};
    g_ui->set_unit_order(unit,g_ui->get_order_type(O::Move),target);
    bool detoured=false,entered=false;
    for(int i=0;i<640;++i) {
        g_ui->state_functions::next_frame();
        if(unit->position.x>=bounds.from.x && unit->position.x<=bounds.to.x) {
            if(unit->position.y<bounds.from.y || unit->position.y>bounds.to.y) detoured=true;
            else entered=true;
        }
    }
    check("36","issued order routes around occupied rectangle",detoured && !entered && g_ui->xy_length(unit->position-target)<=8);
}
static void computer(const std::string& map) {
    setup(map,1);auto& ai=*g_campaign;ai.melee_ai=false;
    auto program=[&](std::initializer_list<uint8_t> ops) {
        auto& bytes=ai.scripts[0];
        bytes.clear();bytes.resize(4);bytes.insert(bytes.end(),ops.begin(),ops.end());
        bytes[0]=uint8_t(bytes.size());
        ai.ai_clock=100; ai.ai_error.clear();
        campaign_ai::thread t;t.owner=1;t.pc=4;t.pos={420,420};t.id=0x37393141;
        return t;
    };
    auto t=program({105,0x78,0x56,0x34,0x12,0,14,0,36,36,2,2,0,36});
    ai.ai_run(t);
    check("37","seed and jump advance to wait",ai.ai_random==0x12345678u && t.pc==17 && !t.done);
    ai.ai_clock=102;ai.ai_run(t);
    check("37","wait 2 skips both following updates",!t.done);
    ai.ai_clock=103;ai.ai_run(t);
    check("37","wait 2 resumes after both updates",t.done);
    t=program({48,0,10,0,36,36,2,3,0,36});
    // The first draw from seed 0 is 0. Chance 0 includes this one boundary value.
    ai.st.lcg_rand_state=0; ai.ai_random=0;auto before=ai.st.total_random_counts;ai.ai_run(t);
    check("37","random jump inclusive zero and shared generator",!t.done && t.pc==13 &&
          ai.st.total_random_counts==before+1 && ai.st.lcg_rand_state==1);
    t=program({112,1,10,0,36,36,2,3,0,36});ai.towns[1].active=true;
    ai.ai_run(t);check("37","town-count exact match",!t.done && t.pc==13);
    t=program({112,2,10,0,36,36,2,3,0,36});ai.ai_run(t);
    check("37","town-count unequal skips jump",t.done);
    t=program({4,79,3,36});ai.towns[1].active=false;ai.ai_run(t);
    check("37","area town and regional attack setting",t.done && ai.towns[1].active &&
          ai.towns[1].center==t.pos && ai.region_policy112s[1].repeat_attacks==3);
    t=program({98,2,1,0,36,97,36});ai.threads.clear();ai.threads.push_back(t);
    ai.ai_run(ai.threads.front());auto killer=t;killer.pc=9;ai.ai_run(killer);
    bool marked=ai.threads.front().kill_state111==2 && !ai.threads.front().done;
    ai.ai_clock=ai.threads.front().wake;ai.ai_run(ai.threads.front());
    check("37","sleeping killable thread removed on waking",marked && ai.threads.front().done);
    // These checks exercise the old, immediate script predicates and unbound-town fault.
    const bool live_rules=ai.game_st.retail_parity224;
    ai.st.game->retail_parity224=false;
    t=program({99,71,36}); ai.region_policy112s[1].attack_phase=1;
    ai.ai_run(t);
    bool wait=t.pc==4 && t.wake==131;
    ai.region_policy112s[1].attack_phase=0;ai.ai_clock=t.wake;
    ai.towns[1].upgrades.push_back({0,1,100});
    ai.ai_run(t);
    check("37","attack and upgrade waits retry the same opcode",wait && t.pc==5 && t.wake==162);
    ai.towns[1].upgrades.clear(); ai.ai_clock=t.wake;ai.ai_run(t);
    check("37","resolved upgrade wait reaches stop",t.done);
    t=program({91,36});ai.ai_run(t);
    check("37","unbound implode reports a script fault",t.done && ai.ai_error.find("requires a town")!=a_string::npos);
    t=program({3,91,36});ai.ai_run(t);
    check("37","bound implode completes normally",t.done && ai.ai_error.empty());
    ai.st.game->retail_parity224=live_rules;
    const int region=int(ai.get_region_at(t.pos)->index);
    int outside=-1;
    for (const auto& r:ai.game_st.regions.regions) {
        if (ai.to_xy(r.center)!=ai.ai_region_center112(region)) {outside=int(r.index); break;}
    }
    require(outside>=0,"Two distinct region centers required");
    ai.regions112[1].clear(); ai.regions112[0].clear(); ai.regions112[2].clear();
    t=program({47,36});
    const xy center=ai.ai_region_center112(region);
    t.script_area197={center,center};
    ai.ai_region112(1,region).state=7; ai.ai_region112(1,outside).state=7;
    ai.ai_run(t);
    check("37","clear_combatdata uses inclusive trigger bounds",ai.ai_region112(1,region).state==0 && ai.ai_region112(1,outside).state==7);
    ai.st.alliances[0][1]=1;ai.st.alliances[1][0]=1;
    ai.st.alliances[2][1]=0;ai.st.alliances[1][2]=1;
    t=program({110,36});ai.ai_run(t);
    check("37","help_iftrouble only changes mutual allies' idle regions",ai.ai_region112(0,outside).state==4 &&
          ai.ai_region112(0,region).state==0 && ai.ai_region112(2,outside).state==0);
    ai.ai_region112(0,outside).state=7;t.pc=4;t.done=false;ai.ai_run(t);
    check("37","help_iftrouble preserves an active ally's state",ai.ai_region112(0,outside).state==7);
    t=program({3,2,9,0,36});t.script_area197={{444,333},{555,777}};
    ai.ai_run(t);ai.threads.clear();ai.threads.push_back(t);
    auto snapshot=save_game();ai.threads.front().script_area197={};ai.threads.front().has_town197=false;
    restore_game(snapshot);
    check("37","save and resume a town-bound sleeping thread and its rectangle",ai.threads.size()==1 &&
          ai.threads.front().has_town197 && ai.threads.front().script_area197.from==xy{444,333} &&
          ai.threads.front().script_area197.to==xy{555,777} && ai.threads.front().wake==110);
    // Enter through the same script directory lookup as a map trigger, then
    // change the map location. An already-running thread owns a rectangle copy.
    auto registered=program({3,2,7,0,36});
    auto& file=ai.scripts[0]; const size_t table=file.size();file.resize(table+32);
    const uint32_t identifier=registered.id;
    for (int i=0;i<4;++i) file[table+i]=uint8_t(identifier>>(8*i));
    file[table+4]=4;
    bwgame::location loc{};loc.area={{330,330},{470,442}};
    ai.st.locations.push_back(loc);ai.threads.clear();ai.ai_start(1,identifier,int(ai.st.locations.size()));
    require(ai.threads.size()==1,"Script directory failed to allocate a thread");
    ai.ai_run(ai.threads[0]);ai.st.locations.back().area={};
    check("37","trigger entry captures rectangle and town at script start",
          ai.threads[0].script_area197.from==loc.area.from && ai.threads[0].script_area197.to==loc.area.to &&
          ai.threads[0].has_town197 && ai.threads[0].wake==108);
    t=program({40,36});ai.ai_run(t);
    check("37","fatal opcode stops only its script",t.done && ai.ai_error.find("Illegal AI script executed.")!=a_string::npos);
    ai.st.updated_rules197=false;
    t=program({2,2,0,36});ai.ai_run(t);ai.ai_clock=102;ai.ai_run(t);
    bool legacy=t.done;
    t=program({48,0,10,0,36,36,2,3,0,36});
    const auto draws=ai.st.total_random_counts;ai.ai_random=0;ai.ai_run(t);
    legacy &= t.done && ai.st.total_random_counts==draws && ai.ai_random==1013904223u;
    t=program({112,2,10,0,36,36,2,3,0,36});ai.ai_run(t);
    check("37","196 AI wait, random and town branches retained",legacy && !t.done);
    ai.st.updated_rules197=true;
    t=program({255});ai.ai_run(t);
    check("37","unsupported opcode diagnostic",t.done && ai.ai_error.find("opcode 255")!=a_string::npos &&
          ai.ai_error.find("at 4 ")!=a_string::npos && ai.ai_error.find("P2")!=a_string::npos);
}
static void area_town(const std::string& map) {
    setup(map,1);
    auto& ai=*g_campaign;
    ai.melee_ai=false;
    ai.towns[1].center={128,128};
    auto* worker=add(U::Terran_SCV,1,{520,528});
    auto* assigned=add(U::Terran_SCV,1,{564,528});
    auto* foreign=add(U::Terran_SCV,0,{548,566});
    auto* outside=add(U::Terran_Command_Center,1,{744,540});
    ai.towns[1].workers.push_back(ai.get_unit_id(assigned));
    auto run=[&](rect area) {
        // Each execution reads the same script through the ordinary interpreter.
        // An exact-town-count jump to WAIT records that the town was registered.
        ai.scripts[0]={13,0,0,0,4,112,2,10,0,36,2,5,0};
        campaign_ai::thread t;
        t.owner=1;t.pc=4;t.pos=(area.from+area.to)/2;t.script_area197=area;
        ai.ai_run(t);return t;
    };
    const rect occupied{{478,480},{610,594}};
    auto t=run(occupied);
    check("37","area town counts separately and anchors on its first unbound worker",
          t.has_town197 && !t.done && t.pc==13 && ai.extra_towns[1].size()==1 &&
          ai.extra_towns[1].front().center==worker->position);
    check("37","area town excludes foreign workers and preserves previous assignments",
          ai.extra_towns[1].size()==1 && ai.extra_towns[1].front().workers==a_vector<unit_id>{ai.get_unit_id(worker)} &&
          ai.towns[1].workers==a_vector<unit_id>{ai.get_unit_id(assigned)} && ai.ai_unit_town(1,worker)==1 &&
          ai.ai_unit_town(1,assigned)==0 && foreign->owner==0);
    auto empty=run({{1450,1450},{1500,1500}});
    check("37","an empty area releases its thread without founding a town",
          empty.done && !empty.has_town197 && ai.extra_towns[1].size()==1);
    auto* depot=add(U::Terran_Command_Center,1,{1000,1000});
    auto* other=add(U::Terran_SCV,1,{1100,1050});
    auto another=run({{900,900},{1200,1200}});
    check("37","a depot inside the area takes precedence over its worker",
          another.has_town197 && ai.extra_towns[1].size()==2 && ai.extra_towns[1].back().center==depot->position &&
          ai.extra_towns[1].back().workers==a_vector<unit_id>{ai.get_unit_id(other)});
    ai.st.updated_rules197=false;ai.extra_towns[1].clear();ai.towns[1].center={128,128};
    run(occupied);
    check("37","196 area town retains the nearby depot outside the trigger rectangle",
          ai.towns[1].center==outside->position && ai.extra_towns[1].empty() && ai.towns[1].workers.size()==1);
}
static void animation(const std::string& map) {
    setup(map,1);
    auto* unit=add(U::Terran_Marine,0,{400,400});
    auto& ui=*g_ui;auto* image=unit->sprite->main_image;
    auto& code=const_cast<iscript_t&>(ui.global_st.iscript).program_data;
    using namespace iscript_opcodes;
    constexpr int op=0x808091;
    auto append=[&](std::initializer_list<int> ins) {
        const size_t pc=code.size();
        code.insert(code.end(),ins.begin(),ins.end());return pc;
    };
    auto state=image->iscript_state;
    for(bool random:{false,true}) {
        auto pos=random?append({op+opc_waitrand,0,0,op+opc_wait,2}):append({op+opc_wait,0,op+opc_wait,2});
        state.program_counter=pos;state.wait=0;
        const auto draws=ui.st.total_random_counts;ui.iscript_execute(image,state);
        bool good=state.wait==255;
        for(int tick=0;tick<255 && good;++tick) {ui.iscript_execute(image,state);good&=state.wait==254-tick;}
        if(good)ui.iscript_execute(image,state);
        check("51",random?"waitrand 0 wraps and draws once":"wait 0 wraps and resumes",good &&
            state.wait==1 && state.program_counter==pos+(random?5:4) && ui.st.total_random_counts==draws+(random?1:0));
    }
    const auto pos=append({op+opc_wait,1,op+opc_wait,3});state.program_counter=pos;state.wait=0;
    ui.iscript_execute(image,state);ui.iscript_execute(image,state);
    check("51","wait one resumes on the next update",state.wait==2 && state.program_counter==pos+4);
    image->iscript_state.animation=iscript_anims::Walking;auto saved=image->iscript_state.program_counter;
    ui.iscript_run_anim(image,iscript_anims::Walking);
    check("51","repeated walking keeps current instruction",image->iscript_state.program_counter==saved);
    image->flags &= ~image_t::flag_has_iscript_animations;
    ui.iscript_run_anim(image,iscript_anims::GndAttkInit);
    check("51","limited script ignores attack transition",image->iscript_state.program_counter==saved);
    struct SoundProbe : state_functions {
        using state_functions::state_functions;
        std::vector<int> sounds;
        void play_sound(int id,xy,const unit_t*,bool) override {sounds.push_back(id);}
    } fx(ui.st);
    // Use normal compiled image instructions with an authored Death entry.
    const auto* originalScript=image->iscript_state.current_script;
    iscript_t::script custom=*originalScript;
    auto death=append({op+opc_playsnd,27,op+opc_wait,1,op+opc_wait,3});
    custom.animation_pc[iscript_anims::Death]=death;
    image->iscript_state.current_script=&custom;
    fx.iscript_run_anim(image,iscript_anims::Death);
    fx.iscript_run_anim(image,iscript_anims::Death);
    fx.iscript_execute(image,image->iscript_state);
    check("51","death sound executes once and resumes at following instruction",fx.sounds==std::vector<int>{27} &&
          image->iscript_state.program_counter==death+6 && image->iscript_state.wait==2);
    auto nonbreaking=append({op+opc_nobrkcodestart,op+opc_wait,1,op+opc_nobrkcodeend,op+opc_wait,1});
    state.program_counter=nonbreaking;state.wait=0;
    auto bound=fx.make_thingy_setter(fx.iscript_unit,unit);
    fx.iscript_execute(image,state);
    bool guarded=fx.u_iscript_nobrk(unit) && bool(unit->sprite->flags&sprite_t::flag_iscript_nobrk);
    fx.iscript_execute(image,state);
    check("51","nonbreaking block enters and releases unit and sprite flags",guarded &&
          !fx.u_iscript_nobrk(unit) && !(unit->sprite->flags&sprite_t::flag_iscript_nobrk));
    // Keep the existing sibling as a sentinel and give the child a known Init.
    auto* sibling=&unit->sprite->images.back();
    require(sibling!=image,"Expected the Marine's shadow sibling");
    auto childType=ImageTypes::IMAGEID_Shield_Overlay;
    auto& childScript=const_cast<iscript_t::script&>(ui.global_st.iscript.scripts.at(fx.get_image_type(childType)->iscript_id));
    auto originalEntry=childScript.animation_pc[iscript_anims::Init];
    childScript.animation_pc[iscript_anims::Init]=append({op+opc_wait,3,op+opc_end});
    image->iscript_state.program_counter=append({op+opc_imgul,int(childType),5,-5,op+opc_wait,4});
    image->offset={125,-125};image->iscript_state.wait=0;sibling->iscript_state.wait=9;
    fx.iscript_execute_sprite(unit->sprite);
    auto it=unit->sprite->images.iterator_to(*image);auto* child=&*++it;
    check("51","relative underlay insertion, signed offset wrapping, and one Init",child!=sibling &&
          child->image_type->id==childType && child->offset==xy{-126,126} && child->iscript_state.wait==2 && &*++it==sibling &&
          sibling->iscript_state.wait==8);
    fx.iscript_execute_sprite(unit->sprite);fx.iscript_execute_sprite(unit->sprite);fx.iscript_execute_sprite(unit->sprite);
    it=unit->sprite->images.iterator_to(*image);
    check("51","expired overlay unlinks without skipping following sibling",&*++it==sibling && sibling->iscript_state.wait==5);
    childScript.animation_pc[iscript_anims::Init]=originalEntry;
    image->iscript_state.current_script=originalScript;
    ui.st.updated_rules197=false;state.wait=0;state.program_counter=append({op+opc_wait,0,op+opc_wait,2});
    ui.iscript_execute(image,state);
    check("51","196 compiled zero-wait timing retained",state.wait==-1);
    ui.st.updated_rules197=true;

}
static void mineral_overlay(const std::string& map) {
    setup(map,1);
    auto& ui=*g_ui;
    auto* worker=add(U::Terran_SCV,0,{728,820});
    auto* field=add(U::Resource_Mineral_Field,11,{788,820});
    auto* base=add(U::Terran_Command_Center,0,{560,820});
    ui.set_unit_resources(field,80);
    const auto minerals=ui.st.current_minerals[0];
    ui.unit_gather_resources_from(worker,field);
    auto cargo=[&]{return ui.find_image(worker->sprite,ImageTypes::IMAGEID_Mineral_Chunk_Type1,ImageTypes::IMAGEID_Mineral_Chunk_Type2);};
    bool visible=cargo()!=nullptr && worker->worker.resources_carried==8;
    ui.set_unit_order(worker,ui.get_order_type(O::ReturnMinerals),base);
    for(int i=0;i<600 && ui.st.current_minerals[0]==minerals;++i) ui.state_functions::next_frame();
    check("51","carrying overlay follows eight minerals until deposit",visible && !cargo() && !worker->worker.resources_carried &&
          ui.st.current_minerals[0]==minerals+8);
}
int main(int argc,char**argv) {
    try {
        require(argc==3,"Supply original core directory and gameplay113-stopped.scx");
        std::string core=argv[1];
        open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");open_archive(2,core+"/patch_rt.mpq");
        formation(argv[2]);slide(argv[2]);path_order(argv[2]);computer(argv[2]);area_town(argv[2]);animation(argv[2]);mineral_overlay(argv[2]);close_game();
        return failures ? 1 : 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 2;}
}
