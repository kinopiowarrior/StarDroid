// Compare order permissions, context clicks, and production without advancing the simulation.
// Synthetic rows change one input at a time. No mutated fixture is saved or stepped.
#define main orig_main
#include "native_ums_triggers89.cpp"
#undef main
#include <cstdio>
#include <fstream>

#ifndef SOURCE_241
#include "compare242/flows.inc"
#endif

static int run242(int argc, char** argv) {
#include "compare236/init.inc"
    const std::string mode = argv[2];
    if (mode == "dat") {
        for (auto n : {"units","weapons","orders","sprites","images","techdata","upgrades"}) {
            a_vector<uint8_t> data;
            g.load_data_file(data, format("arr/%s.dat", n));
            std::ofstream f(std::string(argv[3])+"/"+n+".dat", std::ios::binary);
            f.write((const char*)data.data(), data.size());
            check(bool(f), "Unable to write extracted data");
        }
        return 0;
    }
    bool eud = mode=="eud" || mode=="eud241";
    bool prior = mode=="prior" || mode=="eud241";
    check(eud || prior || mode=="current", "Unknown fixture profile");
    g.st.game->eud_enabled95 = eud;
#ifndef SOURCE_241
    g.st.game->retail_parity242 = !prior;
    check(g.stock_rules242() == (!eud && !prior), "Unexpected rule profile");
#endif
    g.set_volume(0);
    std::vector<unit_t*> existing;
    for (auto* z : g.find_units(g.map_bounds())) existing.push_back(z);
    for (auto* z : existing) if (!g.us_hidden(z)) g.hide_unit(z);
    auto* u = make(U::Terran_Marine,0,{960,960});
    auto* target = make(U::Terran_Marine,0,{1056,960});
    auto* parent = make(U::Terran_Marine,0,{1152,960});
    auto* lab = make(U::Terran_Marine,0,{1248,960});
    auto* facility = make(U::Terran_Marine,0,{1344,960});
    auto init = [&](unit_t* z, int id, int owner=0) {
        z->owner=owner;
        z->unit_type=g.get_unit_type(U(id));
        z->status_flags=1u | (g.ut_building(z)?2u:0u) | (g.ut_flyer(z)?4u:0u)
                          | (g.ut_can_move(z)?0x20000u:0u);
        z->order_type=g.get_order_type(Orders::PlayerGuard);
        z->secondary_order_type=g.get_order_type(Orders::Nothing);
        z->order_state=0;
        z->hp=z->unit_type->hitpoints;
        z->stasis_timer=z->lockdown_timer=z->maelstrom_timer=0;
        z->sprite->visibility_flags=255;
        z->sprite->owner=owner;
        z->detected_flags=255;
        z->carrying_flags=0;
        z->order_target.unit=z->current_build_unit=nullptr;
        z->build_queue.clear();
        z->building.addon=nullptr;
        z->building.silo.nuke=nullptr;
        z->building.researching_type=nullptr;
        z->building.upgrading_type=nullptr;
    };
    for(int i=0;i<228;++i) g.st.game->unit_type_allowed[0][U(i)]=true;
    for(int i=0;i<44;++i) g.st.game->tech_available[0][TechTypes(i)]=true;
    for(int i=0;i<61;++i) g.st.game->max_upgrade_levels[0][UpgradeTypes(i)]=3;
    auto config=[&](bool counts, bool tech, int level) {
        for(int i=0;i<228;++i)
            g.st.completed_unit_counts[0][U(i)]=g.st.unit_counts[0][U(i)]=int(counts);
        for(int i=0;i<44;++i) g.st.tech_researched[0][TechTypes(i)]=tech;
        for(int i=0;i<61;++i) g.st.upgrade_levels[0][UpgradeTypes(i)]=level;
    };
    // Rows store all 189 permissions. Include both upgrade states for every carrier.
    for (int m=0;m<12;++m) {
        config(m==1 || m==3 || m==4,m!=1,m==4 || m==8);
        for (int id=0;id<228;++id) {
            init(u,id);
            if (m==2) { if(g.ut_building(u)) continue; u->status_flags|=0x40000000; }
            if (m==3) { if(!g.ut_flying_building(u)) continue; u->status_flags=0x20005u; }
            if (m==4) { if (id!=103 && (id<35 || id>56)) continue; u->status_flags|=16; }
            if (m==5) { if(!g.ut_building(u)) continue; u->status_flags&=~1u; }
            if (m==6) {
                if (id!=7 && !g.unit_is_ghost(u) && id!=63 && id!=68) continue;
                u->order_type=g.get_order_type(Orders(id==7?33:g.unit_is_ghost(u)?129:106));
            }
            if (m==7) { if (id!=2 && id!=19) continue; u->vulture.spider_mine_count=3; }
            if (m==8 && id!=11 && id!=42 && id!=57 && id!=69 && id!=125) continue;
            if (m>=9) {
                if (id!=11 && id!=42 && id!=57 && id!=69 && id!=125 && id!=131 &&
                    id!=132 && id!=133 && (id<203 || id>213)) continue;
                if(m==9) u->stasis_timer=6;
                if(m==10)u->lockdown_timer=6;
                if(m==11)u->maelstrom_timer=6;
            }
            printf("O %d %d %u %d ",m,id,unsigned(u->status_flags),int(u->order_type->id));
            for(int k=0;k<189;k++)
                putchar('0'+g.unit_can_receive_order(u,g.get_order_type(Orders(k)),0));
            puts("");
        }
    }
    auto click=[&](int m,int id,int j,int side,int cargo,int status) {
        init(u,id);
        u->carrying_flags=cargo;
        int action=g.default_action(u);
        auto* o=g.get_default_order(action,u,target->sprite->position,target,nullptr);
        printf("C %d %d %d %d %d %d %u %d %u %d %d\n",m,id,j,side,cargo,status,
               unsigned(target->status_flags),int(target->hp.raw_value),unsigned(u->status_flags),
               action,o?int(o->id):23);
    };
    config(false,true,0);
    for(int m=0;m<=11;++m) for(int j=0;j<228;++j) {
        if(m==2 && j<106)continue;
        if(m==3 && (j<35 || j>56) && j!=103)continue;
        if(m==4 && j>=106)continue;
        if(m==8 && !g.ut_flying_building(g.get_unit_type(U(j))))continue;
        if(m>=9 && (j<106 || j>178))continue;
        for(int owner:{0,1,2}) {
            init(target,j,owner);
            if (g.ut_invincible(target)) target->status_flags |= 0x4000000u;
            if(m>=1 && m<=8) target->hp/=3;
            if(m==2)target->status_flags&=~1u;
            if(m==3)target->status_flags|=16;
            if(m==4)target->status_flags|=0x40000000u;
            if(m==5)target->stasis_timer=10;
            if(m==6)target->status_flags|=0x4000000;
            if(m==7)target->status_flags|=0x400;
            if(m==8)target->status_flags=(target->status_flags&~2u)|4u;
            for(int id:{0,1,7,11,12,30,34,41,42,45,49,64,69,72,83,103,106,111,125,131,154,162})
                click(m,id,j,owner,m==9?1:m==10?2:m==11?4:0,m==5?1:0);
        }
    }
    for(int owner:{0,1,2}) for(int id:{45,49}) for(int state=0;state<4;++state)
    for(int flags:{2,3,5,0x4000003}) for(int raw:{1,127999,191743,191744,191745,191999,192000,192001}) {
        init(target,106,owner);
        target->status_flags=flags;
        target->hp=fp8::from_raw(raw);
        if(state==1)target->stasis_timer=10;
        if(state==2)target->lockdown_timer=10;
        if(state==3)target->maelstrom_timer=10;
        click(12,id,106,owner,0,state);
    }
    for(int id:{7,41,64}) for(int j:{110,149,157,176,177,178,188})
    for(int owner:{0,1,2,11}) for(int cargo:{0,1,2,3,4,5,6,7,8,16,128,129,254,255}) {
        init(target,j,owner);
        if(g.ut_invincible(target))target->status_flags|=0x4000000u;
        click(13,id,j,owner,cargo,0);
    }
    // Actual production, research and upgrade gates. Include both primary and
    // secondary slots, detached, attached and in-progress jobs. No UI command is sent.
    config(true,false,0);
    for(int k:{18,29,32})g.st.tech_researched[0][TechTypes(k)]=true;
    int id,kind,k;
    while(std::cin>>id>>kind>>k) {
        int add=id==113&&k!=120?120:id==114&&k!=115?115:0;
        int host=id==107||id==108?106:id==115?114:id==117||id==118?116:id==120?113:0;
        int prereq=(id==111 && k==1) || (id==106 && k==108)?117:(id==114 && k==12)?118:0;
        for(int m=0;m<=31;++m) {
            init(u,id);
            init(target,add);
            init(parent,host);
            init(facility,116);
            init(lab,prereq);
            if(m>=4 && m<=15 && id<106)continue;
            if(m==10 && !g.ut_flying_building(u))continue;
            if(m>=16 && m<=18 && !add)continue;
            if(m==19 && !host)continue;
            if(m==20 && id!=7)continue;
            if(m>=21 && m<=23 && id!=108)continue;
            if(m>=24 && m<=25 && id<106)continue;
            if(m>=26 && m<=28 && !add)continue;
            if(m>=29 && !prereq)continue;
            parent->building.addon=host?u:nullptr;
            u->building.addon=add?target:nullptr;
            facility->building.addon=prereq?lab:nullptr;
            if(m==1)u->status_flags|=0x40000000u;
            if(m==2)u->status_flags|=0x400;
            if(m==3)u->status_flags&=~1u;
            if(m==4)u->building.researching_type=g.get_tech_type(TechTypes(0));
            if(m==5)u->building.upgrading_type=g.get_upgrade_type(UpgradeTypes(0));
            if(m>=6 && m<=9)for(int n=0;n<(m==6?1:m==7?4:5);n++)
                u->build_queue.push_back(g.get_unit_type(U(m==9?111:0)));
            if(m==10)u->status_flags=5;
            if(m==11 || m==12) {
                u->current_build_unit=target;
                u->secondary_order_type=g.get_order_type(Orders::BuildAddon);
            }
            if(m==13 || m==14 || m==24 || m==25) {
                u->order_target.unit=target;
                auto* order=g.get_order_type(Orders::PlaceProtossBuilding);
                if(m>=24)u->order_type=order;
                else u->secondary_order_type=order;
            }
            if(m==11 || m==13 || m==16 || m==24)target->status_flags&=~1u;
            if(m==15)u->secondary_order_type=g.get_order_type(Orders::BuildAddon);
            if(m==17)target->order_type=g.get_order_type(Orders::Die);
            if(m==18)target->status_flags|=0x400;
            if(m==19){u->status_flags|=0x400;parent->building.addon=nullptr;}
            if(m==20)u->order_type=g.get_order_type(Orders::ConstructingBuilding);
            if(m==21 || m==22)u->building.silo.nuke=target;
            if(m==22 || m==23)u->build_queue.push_back(g.get_unit_type(U(14)));
            if(m==26)u->building.addon=nullptr;
            if(m==27)target->unit_type=g.get_unit_type(U(add==120?115:120));
            if(m==28){u->building.addon=nullptr;u->current_build_unit=target;
                target->status_flags&=~1u;u->secondary_order_type=g.get_order_type(Orders::BuildAddon);}
            if(m==29)lab->order_type=g.get_order_type(Orders::Die);
            if(m==30 || m==31) {
                facility->building.addon=nullptr;
                g.st.completed_unit_counts[0][U(prereq)]=0;
                if(m==30)lab->status_flags&=~1u;
                else lab->owner=11;
            }
            bool ok=kind==1?g.unit_can_research(u,g.get_tech_type(TechTypes(k))):
                    kind==2?g.unit_can_upgrade(u,g.get_upgrade_type(UpgradeTypes(k))):
                            g.unit_can_build(u,g.get_unit_type(U(k)));
            if(m>=30)g.st.completed_unit_counts[0][U(prereq)]=1;
            printf("P %d %d %d %d %d %d %u %d\n",id,kind,k,add,host,m,unsigned(u->status_flags),int(ok));
        }
    }
    return 0;
}
int main(int argc,char**argv) {
    if (argc!=3 && argc!=4) return 1;
    try {
#ifndef SOURCE_241
        if(std::string(argv[2])=="flows")return flows242(argv);
#endif
        return run242(argc,argv);
    }
    catch(const std::exception& e) { std::cerr<<e.what()<<'\n';return 2; }
}
