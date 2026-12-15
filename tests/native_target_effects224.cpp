// Command packets, indexed artwork and the replay viewer using supplied stock game data.
#define main other_trigger_fixture_main
#include "native_ums_triggers89.cpp"
#undef main

static void choose(std::initializer_list<unit_t*> units) {
    g_ui->current_selection_clear();
    for (auto* u : units) g_ui->current_selection_add(u);
    g_ui->outgoing.clear();
    g_ui->rescue_flashes.clear();
    g_ui->fog_flashes223.clear();
    g_ui->marker_start = -1;
}
static std::vector<uint8_t> last_packet() {
    const auto& bytes=g_ui->outgoing;
    std::vector<uint8_t> packet;
    for (size_t i=0;i<bytes.size();) {
        check(i+2<=bytes.size(),"Short command header");
        size_t n=bytes[i]+256*bytes[i+1]; i+=2;
        check(i+n<=bytes.size(),"Short command");
        packet.assign(bytes.begin()+i,bytes.begin()+i+n); i+=n;
    }
    return packet;
}
static void targeting() {
    setup(); auto& ui=*g_ui;
    ui.fog_player=0;
    for (auto& t:ui.st.tiles) { t.explored&=~1; t.visible|=1; }
    auto* marine=make(U::Terran_Marine,0,{1000,1000});
    auto* other=make(U::Terran_Marine,0,{1100,1000});
    auto* bunker=make(U::Terran_Bunker,1,{1248,1000});
    for (auto& t:ui.st.tiles) { t.explored&=~1; t.visible|=1; }
    ui.screen_pos=bunker->position-xy(320,170);
    bunker->sprite->visibility_flags=0;
    choose({marine}); ui.pending_targ=ui.T_ATTACK; ui.issue_target(bunker->position);
    auto p=last_packet();
    check(!ui.select_get_unit_at(bunker->position) && p.size()==11 && p[0]==21 && p[5]==0 && p[7]==int(U::None)
          && p[9]==int(Orders::AttackMove) && ui.marker_start>=0,"Unseen construction leaked to picker/order");
    for (auto& t:ui.st.tiles) t.explored|=1;
    choose({marine}); ui.issue_target(bunker->position); p=last_packet();
    check(!ui.select_get_unit_at(bunker->position) && p.size()==11 && p[0]==21
          && p[7]==int(U::None) && p[9]==int(Orders::AttackMove),"Unexplored building leaked");
    for (auto& t:ui.st.tiles) t.explored&=~1;
    bunker->sprite->visibility_flags=1;
    check(ui.select_get_unit_at(bunker->position)==bunker,"Visible Bunker cannot be picked");
    ui.snapshot_fog_sprite(bunker->sprite,bunker);
    bunker->sprite->visibility_flags=0;
    choose({marine}); ui.issue_default224(bunker->position,false); p=last_packet();
    check(p.size()==10 && p[0]==20 && p[5]==0 && p[7]==int(U::Terran_Bunker) && !ui.fog_flashes223.empty(),
          "Remembered target lost its type or leaked a live identifier");
    std::cout<<"PASS 213 explored/unexplored identity boundary and remembered command encoding\n";

    ui.screen_pos=marine->position-xy(320,170);
    choose({marine}); ui.issue_default224(marine->position,false);
    check(ui.outgoing.empty() && ui.rescue_flashes.empty(),"Sole Marine self-clicked");
    choose({marine,other}); ui.issue_default224(marine->position,false);
    check(last_packet()[0]==203 && ui.rescue_flashes.count(marine->sprite->index),"Group self-member lost its order");
    auto* nexus=make(U::Protoss_Nexus,0,{1500,1160}); nexus->sprite->visibility_flags=1; ui.screen_pos=nexus->position-xy(320,170);
    choose({nexus}); ui.issue_default224(nexus->position,false);
    check(last_packet()[0]==203 && ui.rescue_flashes.count(nexus->sprite->index),"Self-rally lost");
    std::cout<<"PASS 214 single and grouped self-order, rally building exception\n";

    for (bool attack:{false,true}) for(bool visible:{false,true}) {
        bunker->sprite->visibility_flags=visible; choose({marine}); ui.pending_targ=attack?ui.T_ATTACK:ui.T_MOVE;
        ui.targeting=true; ui.campaign_control_lock=false; ui.paused=false; ui.spectator=false;
        minimap_action(bunker->position.x,bunker->position.y,false); p=last_packet();
        check(p.size()==11 && p[0]==21 && p[5]==0 && p[7]==int(U::None)
              && p[9]==int(attack?Orders::AttackMove:Orders::Move) && ui.marker_start>=0
              && ui.fog_flashes223.empty() && ui.rescue_flashes.empty(),"Minimap command acquired a target");
    }
    std::cout<<"PASS 215 actual minimap Move/Attack over visible and remembered subjects\n";
    const xy blank=marine->position+xy(15,-125);
    choose({bunker}); ui.issue_default224(blank,false);
    check(ui.outgoing.empty()&&ui.marker_start<0,"Enemy ground click accepted");
    choose({marine}); marine->stasis_timer=15; ui.issue_default224(blank,false);
    check(ui.outgoing.empty()&&ui.marker_start<0,"Stasis ground click accepted");
    choose({marine,other}); ui.issue_default224(blank,true); check(!ui.outgoing.empty()&&ui.marker_start>=0,"Mixed group lost valid order");
    marine->stasis_timer=0; choose({marine}); ui.issue_default224(blank,false);
    check(!ui.outgoing.empty()&&ui.marker_start>=0,"Healthy ground click suppressed");
    std::cout<<"PASS 285 right-click eligibility, mixed groups, and minimap\n";
}

static void images() {
    setup(); auto& ui=*g_ui;
    auto* a=make(U::Terran_Wraith,0,{920,960});
    auto* b=make(U::Terran_Wraith,0,{1120,960});
    auto* top=ui.sprite_pick_order224(a->sprite)>ui.sprite_pick_order224(b->sprite)?a:b;
    for(int d:{-1,1}) {
        ui.move_unit(b,a->position+xy(d,0)); ui.screen_pos=a->position-xy(320,180);
        int n=0;
        for(int y=-32;y<=32;++y) for(int x=-32;x<=32;++x) {
            auto p=a->position+xy(x,y);
            if(!ui.unit_has_clickable_image_data_at(a,p)||!ui.unit_has_clickable_image_data_at(b,p))continue;
            ++n; check(ui.select_get_unit_at(p)==top,"Covered aircraft picked");
        }
        check(n>300,"Aircraft overlap fixture");
    }
    std::cout<<"PASS 277 both spatial search orders, every opaque overlap pixel\n";
    auto* m=make(U::Terran_Marine,0,{1240,960});
    ui.screen_pos=m->position-xy(320,180); m->sprite->visibility_flags=1;
    ui.flash_target(m); int start=ui.st.current_frame;
    auto single=[&](bool selected) {
        ui.ensure_sprite_ui_capacity95(m->sprite->index+1);
        ui.current_selection_sprites_set[m->sprite->index]=selected?m:nullptr;
        std::vector<uint8_t> buf(640*480,253); ui.draw_sprite(m->sprite,buf.data(),640);return buf;
    };
    std::vector<uint8_t> on,off;
    for(int t:{0,8,16,24,31}) {
        ui.st.current_frame=start+t; auto frame=single(true);
        if(t==0)on=frame; else if(t==8)off=frame; else check(frame==(t==24?off:on),"Selected blink phase");
    }
    check(on!=off,"Selected ring stayed solid");
    std::cout<<"PASS 278 selected ring drawn at command phases 0,8,16,24 and expiry\n";
    const std::pair<U,int> buildings[]={{U::Terran_Command_Center,276},{U::Terran_Academy,264},
        {U::Terran_Science_Facility,310},{U::Terran_Control_Tower,283},{U::Terran_Covert_Ops,290},{U::Terran_Nuclear_Silo,314}};
    ui.fog_player=0;
    for(auto entry:buildings) {
        auto* u=make(entry.first,1,{1300,1200}); u->sprite->visibility_flags=1;
        ui.sprite_run_anim(u->sprite,iscript_anims::IsWorking);
        image_t* overlay=nullptr;
        for(int tick=0;tick<50;++tick) {
            overlay=ui.find_image(u->sprite,ImageTypes(entry.second),ImageTypes(entry.second));
            if(overlay&&ui.i_flag(overlay,image_t::flag_hidden)) break;
            ui.iscript_execute_sprite(u->sprite);
        }
        check(overlay&&ui.i_flag(overlay,image_t::flag_hidden),"Stock animation did not enter its hidden phase");
        for (auto& t:ui.st.tiles) {t.explored&=~1;t.visible|=1;}
        ui.screen_pos=u->position-xy(320,180);
        ui.snapshot_fog_sprite(u->sprite,u);
        auto& images=ui.fog_snapshots.at(u->sprite->index).images;
        auto it=std::find_if(images.begin(),images.end(),[&](const image_t& i){return i.image_type==overlay->image_type;});
        check(it!=images.end()&&!(it->flags&image_t::flag_hidden)&&it->frame_index==overlay->frame_index,"Lost frozen working image");
        std::vector<uint8_t> with(640*480,253),without=with;
        ui.draw_fog_snapshot(u->sprite,with.data(),640); images.erase(it);
        ui.draw_fog_snapshot(u->sprite,without.data(),640);
        check(with!=without,"Frozen light contributes no visible pixels");
    }
    std::cout<<"PASS 279 hidden-phase lights of six Terran buildings\n";
}

static void meters() {
    setup(); auto& ui=*g_ui;
    auto* marine=make(U::Terran_Marine,0,{980,1000});
    auto* zealot=make(U::Protoss_Zealot,0,{1180,1000});
    auto* templar=make(U::Protoss_High_Templar,0,{1390,1000});
    auto* brood=make(U::Zerg_Broodling,0,{1530,1000});
    constexpr uint8_t untouched=253;
    auto render=[&](unit_t* u) {
        std::vector<uint8_t> buf(640*480,untouched);
        ui.draw_health_bars(u->sprite,u,buf.data(),640);return buf;
    };
    auto cropped=[&](const auto& buf) {
        auto it=std::find_if(buf.begin(),buf.end(),[&](auto c){return c!=untouched;});
        check(it!=buf.end(),"No meter pixels");return int(it-buf.begin());
    };
    for(auto* u:{marine,zealot}) {
        int rows=u==marine?5:7;
        ui.screen_pos=u->position-xy(320,180);
        auto buf=render(u); int y=cropped(buf)/640;
        for(int top:{-1,0,480-rows,481-rows}) {
            auto original=ui.screen_pos; ui.screen_pos.y+=y-top; buf=render(u); ui.screen_pos=original;
            bool drawn=std::any_of(buf.begin(),buf.end(),[&](auto c){return c!=untouched;});
            check(drawn==(top>=0&&top+rows<=480),"Partial health/shield bar");
        }
    }
    ui.screen_pos=marine->position-xy(320,180);
    int marine_y=cropped(render(marine))/640;
    ui.hd2_visible_height=marine_y+4;
    auto clipped=render(marine);
    check(std::all_of(clipped.begin(),clipped.end(),[&](auto c){return c==untouched;}),"Mobile battlefield edge drew a partial bar");
    ui.hd2_visible_height=-1;
    std::cout<<"PASS 280 Marine and Zealot top/bottom clipping and fully visible controls\n";
    zealot->hp=fp8::integer(60); zealot->shield_points=fp8::integer(30);
    ui.screen_pos=zealot->position-xy(320,180); auto buf=render(zealot); int i=cropped(buf);
    // Palette selectors from PC 0x47A350 and 0x47A120 at their left join.
    int edge[4][7]={{18,18,18,18,18,18,18},{18,3,18,18,10,10,18},
                     {18,3,3,18,18,11,18},{18,4,4,18,4,18,18}};
    for(int y=0;y<4;++y)for(int x=0;x<7;++x) {
        int idx=edge[y][x],actual=buf[i+y*640+x],expected=ui.img.hp_bar_colors.at(idx);
        if(actual!=expected)std::cerr<<"shield pixel "<<x<<","<<y<<" expected "<<expected<<" got "<<actual<<" HP "<<ui.unit_hp_percent(zealot)<<"\n";
        check(actual==expected,"Shield bevel mismatch");
    }
    // Complete 22-by-7 output from the original 0x47A820, including both component blitters.
    const uint32_t pc_hash[] = {0xa94611db,0x1bccc6db,0x87c169f7,0x4d4905cf};
    for (int left=0;left<4;++left) {
        ui.screen_pos.x=zealot->position.x-11+left;
        auto actual=render(zealot);
        int begin=cropped(actual);
        uint32_t hash=2166136261u;
        for (int y=0;y<7;++y) for(int x=0;x<22-left;++x)
            hash=(hash^actual[begin+y*640+x])*16777619u;
        check(hash==pc_hash[left],"Retail whole shield/hull pixel mismatch");
    }
    std::cout<<"PASS 281 stock Zealot shield and hull join\n";
    for(auto* u:{templar,brood}) {
        ui.screen_pos=u->position-xy(320,180);
        u->owner=0; auto own=render(u); u->owner=1; auto foreign=render(u);
        check(cropped(own)==cropped(foreign)&&own!=foreign,"Caster/lifetime bar position or privacy");
    }
    // If the full caster sprite crosses the top edge, PC 0x47A820 draws
    // the hull at the clipped sprite origin as long as all seven rows fit.
    ui.screen_pos=templar->position-xy(320,180);
    auto origin=ui.screen_pos;
    int first=cropped(render(templar))/640;
    for(int clipped:{1,6,7}) {
        ui.screen_pos.y=origin.y+first+clipped;
        auto frame=render(templar);
        auto count=std::count_if(frame.begin(),frame.end(),[&](auto c){return c!=untouched;});
        check(count==(clipped<7?154:0),"Caster clipping discarded or displaced an intact hull meter");
        if (count) check(cropped(frame)/640==0,"Clipped caster hull has the wrong origin");
    }
    std::cout<<"PASS 282 caster and Broodling private meter origins\n";
    ui.playback100.active=true; ui.spectator=true;
    ui.screen_pos=templar->position-xy(320,180);
    auto diff=[&](int owner){templar->owner=owner;templar->energy=fp8::integer(1); auto low=render(templar);templar->energy=fp8::integer(199);return low!=render(templar);};
    check(!diff(1)&&diff(0),"Replay leaked foreign energy");
    std::cout<<"PASS 284 replay energy preserves local-owner meter\n";
    ui.playback100.active=false;ui.spectator=false;
    auto* pylon=make(U::Protoss_Pylon,0,{1730,1000});ui.screen_pos=pylon->position-xy(320,180);
    if (!pylon->building.pylon.psi_field_sprite) ui.order_InitializePsiProvider(pylon);
    choose({pylon});
    auto field=[&] {std::vector<uint8_t> p(640*480,untouched);ui.draw_psi_fields(p.data(),640);return std::count_if(p.begin(),p.end(),[&](auto c){return c!=untouched;});};
    check(field()>0,"Live Pylon lacked psi"); ui.playback100.active=true; check(!field(),"Replay Pylon displayed psi");
    std::cout<<"PASS 283 live/replay selected Pylon power field\n";
}
int main(int argc,char** argv) {
    try {
        check(argc==2,"Supply stock core MPQs");std::string d=argv[1];
        open_archive(0,d+"/StarDat.mpq");open_archive(1,d+"/BrooDat.mpq");open_archive(2,d+"/patch_rt.mpq");
        targeting();images();meters();close_game();std::cout<<checks<<" assertions passed\n";return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
