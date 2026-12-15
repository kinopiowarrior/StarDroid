// Initial-unit semantics checked against the primary CHK format reference:
// https://docs.scmjs.dev/chk/unit/ and /chk/uprp/ (classic 1.16.1 checks).
// The base map supplies terrain only; every tested UNIT/PTEx record is synthetic.
// g++ -std=c++17 -O1 -pthread -I native-engine tests/native_ums_loader91.cpp -o loader91
// loader91 /path/to/MPQs app/src/main/assets/native/weave.scx
#define main mapdata89_main
#include "native_ums_mapdata89.cpp"
#undef main

static unit_t* only(game_player& player,U type,int owner=0) {
    unit_t* result=nullptr;
    for(auto* u:ptr(player.st().player_units[owner]))if(player.funcs().unit_is(u,type)) {
        check(!result,"Expected one fixture unit of the requested type");result=u;
    }
    check(result,"Fixture unit was not placed");return result;
}
static xy clear_position(game_player& player,const Fixture& base,U type) {
    load(player,base);const auto& g=player.funcs();
    for(int y=256;y<g.game_st.map_height-256;y+=32)for(int x=256;x<g.game_st.map_width-256;x+=32)
        if(g.unit_type_can_fit_at(g.get_unit_type(type),xy(x,y)))return xy(x,y);
    throw std::runtime_error("No usable fixture terrain");
}
static Bytes linked_unit(U type,xy pos,uint32_t serial,uint32_t related=0,int flags=0,int owner=0) {
    auto b=unit(type,owner,pos);put(b,0,serial);put(b,10,flags,2);put(b,32,related);return b;
}
static void technology(Fixture& f,TechTypes tech,bool researched,bool available=true,int owner=0) {
    auto& b=f.at("PTEx");size_t t=size_t(tech),n=44;
    b[owner*n+t]=available;b[12*n+owner*n+t]=researched;b[26*n+owner*n+t]=0;
}
static void percentages91(game_player& player,const Fixture& base) {
    for(int percent:{0,1,50,100,101,255}) {
        auto f=base;auto b=unit(U::Protoss_Arbiter,0,xy(256,256),14);
        b[17]=b[18]=b[19]=percent;f.set("UNIT",b);load(player,f);
        auto* u=only(player,U::Protoss_Arbiter);int expected=percent>100?100:percent;
        check(u->hp==fp8::from_raw(std::max<decltype(u->hp.raw_value)>(1,u->unit_type->hitpoints.raw_value*expected/100)),"UNIT HP percentage did not clamp or preserve minimum 1/256 HP");
        check(u->shield_points==fp8::integer(u->unit_type->shield_points*expected/100),"UNIT shield percentage exceeded maximum");
        check(u->energy==player.funcs().unit_max_energy(u)*expected/100,"UNIT energy percentage exceeded maximum");
    }
    auto f=base;auto b=unit(U::Protoss_Arbiter,0,xy(256,256));b[17]=b[18]=b[19]=0;
    f.set("UNIT",b);load(player,f);auto* u=only(player,U::Protoss_Arbiter);
    check(u->hp==u->unit_type->hitpoints&&u->shield_points==fp8::integer(u->unit_type->shield_points),"Unset percentage fields changed default durability");
    std::cout<<"PASS UNIT HP/shield/energy percentages: 0/1/50/100/101/255, minimum HP and absent validity bits\n";
}
static void addon_links91(game_player& player,const Fixture& base) {
    using Pair=std::pair<U,U>;
    for(auto types:{Pair{U::Terran_Command_Center,U::Terran_Comsat_Station},Pair{U::Terran_Command_Center,U::Terran_Nuclear_Silo},
        Pair{U::Terran_Factory,U::Terran_Machine_Shop},Pair{U::Terran_Starport,U::Terran_Control_Tower},
        Pair{U::Terran_Science_Facility,U::Terran_Covert_Ops},Pair{U::Terran_Science_Facility,U::Terran_Physics_Lab}}) {
        load(player,base);const auto& g=player.funcs();xy pos(512,512);
        const auto* pt=g.get_unit_type(types.first);const auto* at=g.get_unit_type(types.second);
        xy socket=pos-pt->placement_size/2+at->addon_position+at->placement_size/2;
        auto run=[&](uint32_t parent_ref,uint32_t addon_ref,int flag,bool reverse,bool split,bool duplicate,U addon_type,bool expect) {
            auto f=base;auto a=linked_unit(types.first,pos,0xf0000001,parent_ref,flag);
            auto b=linked_unit(addon_type,socket,0xf0000002,addon_ref,flag);
            if(split){f.set("UNIT",a);f.add("UNIT",b);}else{
                Bytes records=reverse?b:a;append(records,reverse?a:b);
                if(duplicate)append(records,linked_unit(U::Terran_Supply_Depot,xy(256,256),0xf0000002));
                f.set("UNIT",records);
            }
            load(player,f);auto* parent=only(player,types.first);auto* addon=only(player,addon_type);
            check((parent->building.addon==addon)==expect,"Addon reciprocal link/type/section semantics failed");
            check(player.funcs().addon_is_attached(addon)==expect,"Addon functional attachment disagrees with link");
        };
        for(int flags:{0,0x200,0x400,0xffff})run(0xf0000002,0xf0000001,flags,false,false,false,types.second,true);
        run(0xf0000002,0xf0000001,0,true,false,false,types.second,true);
        run(0xf0000002,0,0x200,false,false,false,types.second,false);
        run(0,0xf0000001,0x200,false,false,false,types.second,false);
        run(0,0,0x200,false,false,false,types.second,false);
        run(0xf0000002,0xf0000001,0,false,true,false,types.second,false);
        run(0xf0000002,0xf0000001,0,false,false,true,types.second,false);
        U wrong=types.first==U::Terran_Factory?U::Terran_Comsat_Station:U::Terran_Machine_Shop;
        run(0xf0000002,0xf0000001,0,false,false,false,wrong,false);
    }
    std::cout<<"PASS all six addon types: reciprocal IDs, ignored 0/0x200/0x400/0xffff flags, high serials, reverse records, one-sided/unlinked/socket-only, split sections, duplicate IDs and wrong types\n";
}
static void nydus_links91(game_player& player,const Fixture& base) {
    xy first(512,512),second(1024,1024),third(1536,1536);
    auto verify=[&](const Fixture& f,bool linked) {
        load(player,f);unit_t *a=nullptr,*b=nullptr;
        for(auto* u:ptr(player.st().player_units[0]))if(player.funcs().unit_is_nydus(u)) {
            if(u->position==first)a=u;if(u->position==second)b=u;
        }
        check(a&&b,"Nydus fixture endpoints missing");
        check((a->building.nydus.exit==b)==linked&&(b->building.nydus.exit==a)==linked,"Nydus reciprocal pair mismatch");
    };
    for(int flags:{0,0x200,0x400,0xffff}) {
        auto f=base;Bytes b=linked_unit(U::Zerg_Nydus_Canal,first,1,2,flags);
        append(b,linked_unit(U::Zerg_Nydus_Canal,second,2,1,flags));f.set("UNIT",b);verify(f,true);
        Bytes reverse(b.begin()+36,b.end());append(reverse,Bytes(b.begin(),b.begin()+36));f.set("UNIT",reverse);verify(f,true);
    }
    for(int mutation=0;mutation<6;++mutation) {
        auto f=base;auto a=linked_unit(U::Zerg_Nydus_Canal,first,1,2,0x400);
        auto b=linked_unit(U::Zerg_Nydus_Canal,second,2,1,0x400);Bytes c;
        if(mutation==0)put(b,32,0); // one-sided
        if(mutation==1){put(a,32,1);put(b,32,2);} // self links
        if(mutation==2)put(b,32,3); // A->B->C->A, no reciprocal pair
        if(mutation==2)c=linked_unit(U::Zerg_Nydus_Canal,third,3,1);
        if(mutation==3)c=linked_unit(U::Zerg_Nydus_Canal,third,1,2); // duplicate serial
        if(mutation==4){put(a,32,12345);put(b,32,12346);} // missing targets
        if(mutation==5){f.set("UNIT",a);f.add("UNIT",b);} // cross-section
        else {append(a,b);append(a,c);f.set("UNIT",a);}verify(f,false);
    }
    // An unrelated one-sided declaration cannot steal a valid reciprocal pair.
    auto f=base;Bytes b=linked_unit(U::Zerg_Nydus_Canal,third,3,2);
    append(b,linked_unit(U::Zerg_Nydus_Canal,first,1,2));append(b,linked_unit(U::Zerg_Nydus_Canal,second,2,1));
    f.set("UNIT",b);verify(f,true);
    for(auto* u:ptr(player.st().player_units[0]))if(u->position==third)check(!u->building.nydus.exit,"One-sided third canal stole reciprocal exit");
    std::cout<<"PASS Nydus reciprocal pairing, ignored flags/order, one-sided/self/missing/cyclic/duplicate/split references and extra incoming declaration\n";
}
static void initial_states91(game_player& player,const Fixture& base) {
    const xy position=clear_position(player,base,U::Zerg_Lurker);
    for(auto entry:{std::pair<U,TechTypes>{U::Terran_Ghost,TechTypes::Personnel_Cloaking},
        {U::Terran_Wraith,TechTypes::Cloaking_Field},{U::Zerg_Hydralisk,TechTypes::Burrowing}}) {
        int bit=entry.second==TechTypes::Burrowing?2:1;
        for(bool researched:{false,true})for(bool available:{false,true}) {
            auto f=base;technology(f,entry.second,researched,available);
            auto b=unit(entry.first,0,position);put(b,12,bit,2);put(b,26,bit,2);f.set("UNIT",b);load(player,f);
            auto* u=only(player,entry.first);bool active=bit==2?player.funcs().u_burrowed(u):player.funcs().u_requires_detector(u);
            check(active==(researched&&available),"Initial cloak/burrow ignored owner technology restrictions");
            if(bit==2&&active)check(u->order_type->id==Orders::Burrowed,"Initial burrow remained an in-progress command");
        }
        auto f=base;technology(f,entry.second,true);auto b=unit(entry.first,0,position);put(b,26,bit,2);
        f.set("UNIT",b);load(player,f);auto* u=only(player,entry.first);
        check(!(bit==2?player.funcs().u_burrowed(u):player.funcs().u_requires_detector(u)),"Invalid initial state bit was applied");
    }
    for(auto entry:{std::pair<U,TechTypes>{U::Zerg_Lurker,TechTypes::Burrowing},
        {U::Hero_Hunter_Killer,TechTypes::Burrowing},{U::Hero_Sarah_Kerrigan,TechTypes::Personnel_Cloaking},
        {U::Hero_Tom_Kazansky,TechTypes::Cloaking_Field}}) {
        auto f=base;technology(f,entry.second,false);int bit=entry.second==TechTypes::Burrowing?2:1;
        auto b=unit(entry.first,0,position);put(b,12,bit,2);put(b,26,bit,2);f.set("UNIT",b);load(player,f);
        auto* u=only(player,entry.first);check(bit==2?player.funcs().u_burrowed(u):player.funcs().u_requires_detector(u),"Hero/Lurker initial state lost research exemption");
    }
    auto f=base;f.set("UNIT",unit(U::Protoss_Observer,0,position));load(player,f);
    check(player.funcs().u_requires_detector(only(player,U::Protoss_Observer)),"Technology gating removed innate cloak");
    std::cout<<"PASS initial cloak/burrow researched/unresearched/disabled technology, validity bits, immediate burrow, hero/Lurker exemptions and innate Observer cloak\n";
}
int main(int argc,char** argv) {try {
    if(argc<3)throw std::runtime_error("Usage: native_ums_loader91 MPQ_DIRECTORY BASE_MAP.scx [all|percentages|addons|nydus|states]");
    game_player player((const char*)argv[1]);Fixture base(argv[2]);std::string mode=argc>3?argv[3]:"all";
    if(mode=="all"||mode=="percentages")percentages91(player,base);
    if(mode=="all"||mode=="addons")addon_links91(player,base);
    if(mode=="all"||mode=="nydus")nydus_links91(player,base);
    if(mode=="all"||mode=="states")initial_states91(player,base);
    if(!checks)throw std::runtime_error("Unknown loader91 test mode");
    std::cout<<"PASS "<<checks<<" UMS loader91 checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
