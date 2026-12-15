// Stock data is supplied by the caller. Uses the normal campaign damage and scoring callbacks.
#define main selection_voice_fixture_main
#include "native_selection_voice148.cpp"
#undef main

int main(int argc, char** argv) {
    if (argc != 5) return 2;
    try {
        for (int i = 1; i != 5; ++i) open_archive(i-1, argv[i]);
        int races[8] = {2, 1}, slots[8] = {1, 2};
        configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,true);
        auto& c = *g_campaign;
        auto spawn = [&](U type, int x, int y, int owner) {
            auto* unit = c.create_completed_unit(c.get_unit_type(type), {x,y}, owner);
            need(unit != nullptr, "Could not create fixture unit");
            return unit;
        };
        auto* marine = spawn(U::Terran_Marine, 350, 400, 0);
        auto kill = [&](unit_t* unit) { c.unit_deal_damage(unit,unit->hp,marine,marine->owner); };
        c.st.alliances[0][1] = 1;
        kill(spawn(U::Terran_Marine,500,400,0)); kill(spawn(U::Terran_Marine,540,400,1));
        need(marine->kill_count==0, "Friendly and allied personal kills");
        c.st.alliances[0][1] = 0; c.st.alliances[1][0]=0;
        auto* transport=spawn(U::Terran_Dropship,800,800,1);
        for(int i=0;i<3;++i)c.unit_load_target(transport,spawn(U::Terran_Marine,810+30*i,860,1));
        int lost=c.score_lost[1], deaths=c.deaths[1][0];
        kill(transport);
        need(marine->kill_count==1 && c.score_lost[1]==lost+4 && c.deaths[1][0]==deaths+3,"Loaded transport accounting");
        auto* carrier=spawn(U::Protoss_Carrier,1000,900,0);
        auto* fighter=spawn(U::Protoss_Interceptor,1010,900,0);
        fighter->fighter.parent=carrier;
        auto* victim=spawn(U::Terran_Marine,1060,950,1);
        c.unit_deal_damage(victim,victim->hp,fighter,0);
        need(fighter->kill_count==1 && carrier->kill_count==1,"Interceptor and Carrier credit");
        for (U type:{U::Zerg_Larva,U::Zerg_Egg,U::Zerg_Cocoon,U::Zerg_Lurker_Egg,U::Special_Floor_Gun_Trap}) {
            auto* unit=spawn(type,600+int(type),580,1);
            int kills=c.score_killed[0], losses=c.score_lost[1], previous=c.deaths[1][int(type)];
            kill(unit);
            need(c.score_lost[1]==losses && c.deaths[1][int(type)]==previous+1,"Group-specific casualty");
            need(c.score_killed[0]==kills+int(type==U::Zerg_Larva||type==U::Zerg_Egg),"Group-specific kill");
        }
        c.st.players[0].controller=player_t::controller_user_left;
        int previous_kills=c.score_killed[0]; int typed_kills=c.kills[0][0];
        kill(spawn(U::Terran_Marine,550,470,1));
        need(c.score_killed[0]==previous_kills&&c.kills[0][0]==typed_kills,"Post-departure kill");
        c.st.players[0].controller=player_t::controller_occupied;
        auto* temp=spawn(U::Zerg_Broodling,650,490,1);
        lost=c.score_lost[1];deaths=c.deaths[1][40];temp->remove_timer=1;c.update_unit_values(temp);
        need(c.unit_dying(temp)&&c.score_lost[1]==lost&&c.deaths[1][40]==deaths,"Natural expiry");
        for(bool dark:{false,true}) {
            U type=dark?U::Protoss_Dark_Templar:U::Protoss_High_Templar;
            auto* a=spawn(type,750+dark*64,500,1);auto* b=spawn(type,751+dark*64,500,1);
            auto* order=c.get_order_type(dark?Orders::DarkArchonMeld:Orders::ArchonWarp);
            c.set_unit_order(a,order,b);c.set_unit_order(b,order,a);a->kill_count=150;b->kill_count=150;
            lost=c.score_lost[1];c.order_ArchonWarp(a);
            need(a->kill_count==44&&c.score_lost[1]==lost,"Archon merge and casualty scoring");
        }
        for(U type:{U::Zerg_Scourge,U::Zerg_Infested_Terran,U::Protoss_Scarab}) {
            bool scarab=type==U::Protoss_Scarab;
            auto* u=spawn(type,720+int(type),580,0);
            auto* enemy=spawn(type==U::Zerg_Scourge?U::Terran_Dropship:U::Terran_Marine,900+int(type),620,1);
            c.set_unit_order(u,c.get_order_type(scarab?Orders::ScarabAttack:Orders::SuicideUnit),enemy);
            u->order_state=scarab?6:2;u->order_signal=1;lost=c.score_lost[0];deaths=c.deaths[0][int(type)];
            if(scarab)c.order_ScarabAttack(u);else c.order_SuicideUnit(u);
            need(c.unit_dying(u)&&c.score_lost[0]==lost&&c.deaths[0][int(type)]==deaths,"Self-detonation");
        }
        auto* object=spawn(U(184),1300,800,1);
        auto hp=object->hp;
        c.weapon_deal_damage(c.get_weapon_type(WeaponTypes::Gauss_Rifle),fp8::integer(6),1,object,0_dir,marine,0);
        need(hp-object->hp==128_fp8,"Independent size damage");
        auto* queen=spawn(U::Zerg_Queen,1050,1200,0);auto* defender=spawn(U::Terran_Marine,1250,1200,1);
        auto* helper=spawn(U::Terran_Marine,1280,1200,1);c.st.players[1].controller=player_t::controller_computer_game;
        bullet_t b{};b.owner=0;b.bullet_target=defender;b.bullet_owner_unit=queen;b.weapon_type=c.get_weapon_type(WeaponTypes::Phase_Disruptor);b.hit_flags=1;
        hp=defender->hp;c.bullet_hit(&b);
        need(defender->auto_target_unit==queen&&defender->hp==hp,"Missed-shot retaliation");
        b.weapon_type=c.get_weapon_type(WeaponTypes::Parasite);b.hit_flags=0;defender->auto_target_unit=nullptr;
        queen->order_target.unit=defender;c.bullet_hit(&b);
        need(defender->parasite_flags==1&&defender->auto_target_unit==queen,"Parasite aggression and vision");
        b.weapon_type=c.get_weapon_type(WeaponTypes::Spawn_Broodlings);helper->auto_target_unit=nullptr;
        c.bullet_hit(&b);need(c.unit_dying(defender)&&helper->auto_target_unit==queen,"Broodling retaliation");
        auto* enemyqueen=spawn(U::Zerg_Queen,1000,1400,1);auto* food=spawn(U::Zerg_Zergling,1150,1300,0);
        c.spawn_broodlings(food,enemyqueen);int children=0;
        for(auto* u:ptr(c.st.player_units[1]))if(u->unit_type->id==U::Zerg_Broodling&&!c.unit_dying(u)){
            need(u->military_home_region223==int(c.get_region_at(u->position)->index),"Broodling region");++children;
        }
        need(children==2,"Broodling pair");
        b.weapon_type=c.get_weapon_type(WeaponTypes::Restoration);b.bullet_target=defender;
        defender->parasite_flags=2;c.bullet_hit(&b);need(defender->parasite_flags==2,"Restoration during death");
        auto* dragoon=spawn(U::Protoss_Dragoon,1300,1400,1);
        b.weapon_type=c.get_weapon_type(WeaponTypes::Phase_Disruptor);b.bullet_target=dragoon;b.bullet_owner_unit=nullptr;b.hit_flags=2;
        b.heading=c.direction_from_index(164);hp=dragoon->hp;auto shields=dragoon->shield_points;
        c.set_image_heading_by_index(dragoon->sprite->main_image,28);c.bullet_hit(&b);
        auto* spark=c.find_image(dragoon->sprite,ImageTypes::IMAGEID_Shield_Overlay,ImageTypes::IMAGEID_Shield_Overlay);
        need(spark&&spark->offset==xy(12,-5)&&hp==dragoon->hp&&shields==dragoon->shield_points,"Unowned hallucination spark and mirror");
        auto* sprite=c.get_sprite_type(SpriteTypes::SPRITEID_Ensnare);
        while(c.create_thingy(sprite,{900,800},0)) {}
        c.ensnare(dragoon->position,queen);need(dragoon->ensnare_timer!=0,"Ensnare effect pool exhaustion");
        std::cout<<"Combat impact and casualty checks passed\n";
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n';return 1; }
}
