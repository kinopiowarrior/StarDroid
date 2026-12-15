// Focused build168 regressions. Older harnesses supply infrastructure only.
#define EUD_AI96_NO_MAIN
#include "native_eud_ai96.cpp"
#undef EUD_AI96_NO_MAIN

static void open_orders168(const std::string& map, bool network=true, bool eud=true, unsigned profile=1) {
    close_game();open_archive(3,map);
    int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,network?1:0,0,0,0,0,0,0};
    configured_init(640,480,0,races,controllers,0,true,false,network,nullptr,false,false,true,nullptr,nullptr,0,profile,24);
    check96(g_campaign&&g_ui->game_st.eud_enabled95==eud,"Orders168 fixture admission differs");
}
static void step_orders168() { if(net_active&&!native_replay::is_active())tick96();else native_step(); }
static void byte_orders168(uint32_t base, Orders id, unsigned value) {
    g_campaign->eud95_write_bytes(base+unsigned(id),value,1);
}
static std::array<uint8_t,633> header_orders168() {
    // Resuming a game deliberately disables recording. Exercise the same native
    // writer directly so the restored metadata can be checked without changing
    // that product rule or enabling a replay with a missing initial history.
    std::vector<uint8_t> bytes;size_t history=0;for(const auto& block:g_ui->rep.history)history+=block.size();
    bytes.reserve(g_ui->rep.map_data_size+history+(1u<<20));
    auto writer=data_loading::make_vector_writer(bytes);
    replay_saver_functions(g_ui->rep).save_replay(g_ui->st.current_frame,writer,g_skirmish_expansion);
    auto base=data_loading::data_reader_le(bytes.data(),bytes.data()+bytes.size());
    auto reader=data_loading::make_replay_file_reader(base);
    check96(reader.get<uint32_t>()==0x53526572,"Native replay magic differs");
    std::array<uint8_t,633> h{};reader.get_bytes(h.data(),h.size());return h;
}
static void defaults_orders168(const std::string& map) {
    open_orders168(map,false,false);auto& c=*g_campaign;
    for(unsigned i=0;i<189;++i) {
        const auto& o=c.global_st.order_types.vec[i];
        check96(c.game_st.order_weapon168[i]==unsigned(o.weapon)&&c.game_st.order_tech168[i]==unsigned(o.tech_type)
                &&c.game_st.order_animation168[i]==o.animation,"Ordinary map defaults differ from immutable DAT");
        check96(c.order_weapon168(&o)==o.weapon&&c.order_tech168(&o)==o.tech_type&&c.order_animation168(&o)==o.animation,
                "Ordinary order consumer defaults changed");
    }
    for(int i=0;i<12;++i)step_orders168();
}
static void fields_orders168(const std::string& map) {
    open_orders168(map);auto& c=*g_campaign;c.eud95_initialize();
    auto baseline=net_save();
    const auto originalWeapon=c.game_st.order_weapon168,
        originalTech=c.game_st.order_tech168,originalAnimation=c.game_st.order_animation168;
    const uint32_t bases[]={0x665880u,0x664e00u,0x664d40u};
    const unsigned maxima[]={unsigned(WeaponTypes::None),unsigned(TechTypes::None),28};
    for(unsigned column=0;column<3;++column) {
        net_restore(baseline);const uint32_t base=bases[column];const unsigned maximum=maxima[column];
        for(unsigned i=0;i<188;i+=4) {
            uint32_t value=0;for(unsigned j=0;j<4;++j)value|=((i+j)%(maximum+1))<<(8*j);
            c.eud95_write(base+i,value);check96(c.eud95_read(base+i)==value,"Packed order IDs lost bytes");
        }
        c.eud95_write(base,0x04030201u);
        c.eud95_write(base,0x001b0000u,0x00ff0000u);
        check96(c.eud95_read(base)==0x041b0201u,"Masked order field changed adjacent bytes");
        const auto weapon=c.game_st.order_weapon168,tech=c.game_st.order_tech168,animation=c.game_st.order_animation168;
        const auto overlay=c.st.eud95.dat_overrides;const auto shadow=c.eud95_read_shadow;const auto memoryHash=c.st.eud95.memory_hash;
        for(auto invalid:std::array<std::pair<uint32_t,uint32_t>,2>{{{0x0403ff01u,0xffffffffu},{0x00ff0000u,0x00ff0000u}}}) {
            reject96([&]{c.eud95_write(base,invalid.first,invalid.second);},"Invalid order ID was accepted");
            check96(c.game_st.order_weapon168==weapon&&c.game_st.order_tech168==tech&&c.game_st.order_animation168==animation,
                    "Invalid packed order ID partially mutated native fields");
            check96(c.st.eud95.dat_overrides==overlay&&c.eud95_read_shadow==shadow&&c.st.eud95.memory_hash==memoryHash,
                    "Rejected order ID changed overlay, shadow or payload hash");
        }
        // Entry188 is native-only until the adjacent retail padding is proven.
        reject96([&]{c.eud95_read(base+188);},"Unproven final order DWORD was readable");
        for(unsigned shift:{0u,8u,16u,24u})
            reject96([&]{c.eud95_write(base+188,1u<<shift,255u<<shift);},"Final order/padding byte accepted");
        check96(c.game_st.order_weapon168==weapon&&c.game_st.order_tech168==tech&&c.game_st.order_animation168==animation
                &&c.st.eud95.dat_overrides==overlay&&c.eud95_read_shadow==shadow,"Boundary rejection mutated state before failing");
        auto changed=net_save();const auto expected=world_bytes89();
        net_restore(baseline);net_restore(changed);compare_world89(expected,"Order overlays failed network restore");
        check96(c.game_st.order_weapon168==weapon&&c.game_st.order_tech168==tech&&c.game_st.order_animation168==animation,
                "Restored native order fields differ");
        net_restore(baseline);c.st.eud95.dat_overrides[base+188]=1;
        auto corrupt=net_save();net_restore(baseline);const auto before=world_bytes89();
        reject96([&]{net_restore(corrupt);},"Persisted final order byte bypassed boundary");
        compare_world89(before,"Rejected order overlay restore changed live state");
    }
    net_restore(baseline);
    for(unsigned i=0;i<189;++i) {
        const auto& o=c.global_st.order_types.vec[i];
        check96(unsigned(o.weapon)==originalWeapon[i]&&unsigned(o.tech_type)==originalTech[i]&&o.animation==originalAnimation[i],
                "Per-map edits mutated imported global order types");
    }
    // The compatibility gate must preserve unknown-address handling for older engines.
    c.st.eud_fields168=false;
    for(uint32_t base:bases) {
        reject96([&]{c.eud95_read(base);},"Legacy engine exposed new order fields");
        reject96([&]{c.eud95_write(base,0);},"Legacy engine accepted new order fields");
    }
    reject96([&]{c.eud95_read(0x6d0f60);},"Legacy engine exposed new session field");
    c.st.eud_fields168=true;
    byte_orders168(0x665880,Orders::FireYamatoGun,27);
    byte_orders168(0x664e00,Orders::FireYamatoGun,44);
    byte_orders168(0x664d40,Orders::FireYamatoGun,5);
    open_orders168(map);
    check96(g_campaign->game_st.order_weapon168==originalWeapon&&g_campaign->game_st.order_tech168==originalTech
            &&g_campaign->game_st.order_animation168==originalAnimation,"Fresh map inherited order mutations");
}
static void session_orders168(const std::string& map,const std::string& bad) {
    for(bool network:{false,true}) {
        open_orders168(map,network);auto& c=*g_campaign;c.eud95_initialize();
        c.rep.game_name="A room title longer than twenty four bytes";
        const auto header=header_orders168();
        check96(c.eud95_read(0x6d0f60)==c.eud95_le(header.data()+48)&&c.eud95_le(header.data()+48)==0,
                "Session save hash differs from actual native replay header+48");
        const uint32_t tail=uint32_t(header[45])|(uint32_t(header[46])<<8)|(uint32_t(header[47])<<16);
        check96(c.eud95_read_bytes(0x6d0f5d,4)==tail,
                "Unaligned room-title read did not cross into real zero save hash");
        auto saved=network?net_save():save_game();
        c.eud95_write(0x6d0f60,0x01000001);check96(c.eud95_read(0x6d0f60)==0x01000001,"Destructive session reader lost temporary bits");
        reject96([&]{if(network)net_save();else save_game();},"Incomplete readonly reader was saved");
        c.eud95_write(0x6d0f60,0);check96(c.eud95_read_shadow.empty(),"Restored session reader kept shadow data");
        if(network)net_restore(saved);else restore_game(saved);
        check96(g_campaign->eud95_read(0x6d0f60)==0&&g_campaign->eud95_le(header_orders168().data()+48)==0,
                "Restored native/network session changed save hash");
    }
    open_orders168(bad);bool rejected=false;
    try{for(int i=0;i<4;++i)step_orders168();}
    catch(const std::exception& e){rejected=std::string(e.what()).find("persistent write to read-only data")!=std::string::npos;}
    check96(rejected,"Authored persistent readonly save-hash write was accepted");
}
static void start_spell168(campaign_ui& c,unit_t* caster,Orders order,unit_t* target,xy position) {
    check96(caster&&caster->sprite,"Missing functional caster");
    // A freshly placed Dark Archon still runs its non-interruptible birth
    // animation. Let the native iscript finish before testing an immediate cast.
    for(int i=0;i<180&&(c.u_iscript_nobrk(caster)||c.u_order_not_interruptible(caster));++i)step_orders168();
    check96(!c.u_iscript_nobrk(caster)&&!c.u_order_not_interruptible(caster),"Caster birth animation did not become interruptible");
    c.st.alliances[0][1]=c.st.alliances[1][0]=0;
    if(target)c.set_sprite_visibility(target->sprite,255);
    caster->energy=fp8::integer(0);caster->spell_cooldown=0;
    c.u_unset_movement_flag(caster,2|4|8);caster->pathing_flags&=~2;
    caster->move_target.pos=caster->position;
    caster->heading=c.xy_direction((target?target->position:position)-caster->position);
    check96(c.action_select(0,caster),"Functional caster could not be selected");
    check96(c.action_order(0,c.get_order_type(order),position,target,nullptr,false),"Authored tech-None command rejected by ordinary action path");
    check96(caster->order_type->id==order,"Ordinary command selected the wrong order");
    // Direct stepping isolates the order consumer from incidental target combat.
    auto unit=c.make_thingy_setter(c.iscript_unit,caster);
    auto flingy=c.make_thingy_setter(c.iscript_flingy,caster);
    c.order_Spell(caster);
}
static void consumers_orders168(const std::string& map) {
    open_orders168(map);for(int i=0;i<4;++i)step_orders168();auto& c=*g_campaign;
    check96(c.game_st.order_weapon168[113]==27&&c.game_st.order_tech168[113]==44&&c.game_st.order_animation168[113]==5,
            "Authored Yamato startup mutation did not execute");
    auto saved=net_save();
    auto* caster=find89(UnitTypes::Terran_Battlecruiser,0);auto* victim=find89(UnitTypes::Terran_Goliath,1);
    check96(caster&&victim,"Missing spell target fixture");
    c.move_unit(victim,caster->position+xy(400,0));
    const auto* weapon=c.get_weapon_type(WeaponTypes::Arclite_Shock_Cannon);
    check96(c.units_distance(caster,victim)>c.weapon_max_range(caster,c.get_weapon_type(WeaponTypes::Yamato_Gun))
            &&c.units_distance(caster,victim)<=c.weapon_max_range(caster,weapon),"Custom spell range fixture is not distinct from retail Yamato");
    start_spell168(c,caster,Orders::FireYamatoGun,victim,victim->position);
    check96(caster->order_state==2&&caster->energy==fp8::integer(0),"Custom Yamato did not cast without technology energy");
    // A first GndAttkRpt(5) request correctly enters GndAttkInit(2).
    check96(caster->sprite->main_image->iscript_state.animation==iscript_anims::GndAttkInit,
            "Spell consumer did not enter the map-local ground attack animation");
    {auto unit=c.make_thingy_setter(c.iscript_unit,caster);auto flingy=c.make_thingy_setter(c.iscript_flingy,caster);
        c.sprite_run_anim(caster->sprite,c.order_animation168(caster->order_type));}
    check96(caster->sprite->main_image->iscript_state.animation==iscript_anims::GndAttkRpt,
            "Map-local ground attack repeat did not preserve animation5");
    const int cooldown=c.get_modified_weapon_cooldown(caster,weapon);
    check96(caster->spell_cooldown>=cooldown-1&&caster->spell_cooldown<=cooldown+2,"Spell cooldown did not use custom weapon");
    // Exercise the actual iscript castspell opcode, not only the order helper.
    // A tiny map-local script isolates projectile selection from the Battlecruiser
    // attack animation's unrelated native attackwith instruction.
    constexpr uint32_t code=60000;
    const uint8_t program[]={uint8_t(iscript_opcodes::opc_castspell),uint8_t(iscript_opcodes::opc_wait),1,
                             uint8_t(iscript_opcodes::opc_goto),uint8_t(code+1),uint8_t((code+1)>>8)};
    for(unsigned i=0;i<sizeof(program);++i)c.eud95_write_bytes(0x75000000u+code+i,program[i],1);
    auto* image=caster->sprite->main_image;c.iscript_prepare_raw98(image->iscript_state);
    image->iscript_state.program_counter=c.iscript_raw_tag98|code;image->iscript_state.wait=0;
    {auto unit=c.make_thingy_setter(c.iscript_unit,caster);auto flingy=c.make_thingy_setter(c.iscript_flingy,caster);
        c.iscript_execute(image,image->iscript_state);}
    bool customProjectile=false;
    for(auto* bullet:ptr(c.st.active_bullets))if(bullet->bullet_owner_unit==caster&&bullet->weapon_type==weapon)customProjectile=true;
    check96(customProjectile,"Iscript castspell did not create the map-local weapon projectile");
    // Same overridden weapon rejects an air target although ordinary Yamato can hit air.
    net_restore(saved);caster=find89(UnitTypes::Terran_Battlecruiser,0);auto* air=find89(UnitTypes::Terran_Science_Vessel,0);
    caster->order_type=c.get_order_type(Orders::FireYamatoGun);caster->order_target.unit=air;
    {auto unit=c.make_thingy_setter(c.iscript_unit,caster);
        check96(!c.spell_order_valid(caster),"Custom ground-only spell accepted an air target");
        check96(!c.smart_cast_target113(caster,caster->order_type,air),"Smart casting ignored the custom ground-only weapon");
        byte_orders168(0x665880,Orders::FireYamatoGun,unsigned(WeaponTypes::Yamato_Gun));
        check96(c.spell_order_valid(caster),"Retail Yamato control did not accept the same air target");
        check96(c.smart_cast_target113(caster,caster->order_type,air),"Smart casting did not accept the retail air-capable weapon");}
    // Exercise AI target selection with one nearby air target. The ground target
    // is moved outside the search range, making the custom weapon consequential.
    net_restore(saved);caster=find89(UnitTypes::Terran_Battlecruiser,0);victim=find89(UnitTypes::Terran_Goliath,1);
    air=find89(UnitTypes::Terran_Science_Vessel,0);c.set_unit_owner(air,1,false);
    c.move_unit(air,caster->position+xy(128,0));c.move_unit(victim,xy(1800,1800));
    c.st.alliances[0][1]=c.st.alliances[1][0]=0;c.set_sprite_visibility(air->sprite,255);
    caster->energy=fp8::integer(200);c.st.tech_researched[0][TechTypes::Yamato_Gun]=true;
    byte_orders168(0x664e00,Orders::FireYamatoGun,unsigned(TechTypes::Yamato_Gun));
    check96(c.ai_spell_ready(caster,Orders::FireYamatoGun)&&c.ai_spell_enemy(caster,air),"AI spell control is not eligible");
    check96(!c.ai_unit_spell(caster,Orders::FireYamatoGun),"AI custom ground-only spell selected the air target");
    byte_orders168(0x665880,Orders::FireYamatoGun,unsigned(WeaponTypes::Yamato_Gun));
    check96(c.ai_unit_spell(caster,Orders::FireYamatoGun)&&caster->order_target.unit==air,"AI did not consume the restored air-capable weapon");
    byte_orders168(0x664e00,Orders::FireYamatoGun,unsigned(TechTypes::None));
    check96(!c.ai_spell_ready(caster,Orders::FireYamatoGun)&&!c.ai_casting(caster),"AI treated technology None44 as a normal spell");
    for(auto test:std::array<std::pair<UnitTypes,Orders>,2>{{{UnitTypes::Terran_Science_Vessel,Orders::CastEMPShockwave},{UnitTypes::Protoss_Dark_Archon,Orders::CastMaelstrom}}}) {
        net_restore(saved);caster=find89(test.first,0);const xy destination=caster->position+xy(64,0);
        start_spell168(c,caster,test.second,nullptr,destination);
        check96(caster->order_state==2&&caster->energy==fp8::integer(0),"None-tech area spell consumed invalid technology44 or failed");
    }
}
static void signed_hp168(const std::string& map) {
    for(bool network:{false,true}) {
        open_orders168(map,network);auto& c=*g_campaign;c.eud95_initialize();
        auto* u=find89(UnitTypes::Hero_Devouring_One,0);
        check96(u,"Missing signed-HP control unit");
        const uint32_t address=c.eud95_unit_pointer(u)+8;
        const uint32_t shields=c.eud95_unit_pointer(u)+0x60;
        // Poker's visible type54 control has max1700 and current-378HP.
        const uint32_t maximum=0x662350u+unsigned(u->unit_type->id)*4;
        c.eud95_write(maximum,1700u*256u);
        // Enable a visible shield panel too, so both signed counters are rendered.
        c.eud95_write_bytes(0x6647b0u+unsigned(u->unit_type->id),1,1);
        c.eud95_write_bytes(0x660e00u+unsigned(u->unit_type->id)*2,200,2);
        for(int32_t raw:{-378,-378*256,-0x01000000}) {
            c.eud95_write(address,uint32_t(raw));
            check96(u->hp.raw_value==raw&&c.eud95_read(address)==uint32_t(raw)&&c.eud95_read_shadow.empty(),
                    "Bounded negative CUnit HP did not remain live signed24.8");
        }
        c.eud95_write(address,uint32_t(-378*256));
        for(int32_t raw:{-5*256,-0x01000000}) {
            c.eud95_write(shields,uint32_t(raw));
            check96(u->shield_points.raw_value==raw&&c.eud95_read(shields)==uint32_t(raw)&&c.eud95_read_shadow.empty(),
                    "Bounded negative shields did not remain live signed24.8");
        }
        c.eud95_write(shields,uint32_t(-5*256));
        const auto overlay=c.st.eud95.dat_overrides;const auto shadow=c.eud95_read_shadow;
        for(uint32_t raw:{uint32_t(-0x01000001),0x80000000u}) {
            reject96([&]{c.eud95_write(address,raw);},"Unsafe negative CUnit HP was accepted");
            check96(u->hp.raw_value==-378*256&&c.st.eud95.dat_overrides==overlay&&c.eud95_read_shadow==shadow,
                    "Rejected negative HP partially changed live/overlay state");
            reject96([&]{c.eud95_write(shields,raw);},"Unsafe negative CUnit shields were accepted");
            check96(u->shield_points.raw_value==-5*256&&c.st.eud95.dat_overrides==overlay&&c.eud95_read_shadow==shadow,
                    "Rejected negative shields partially changed live/overlay state");
        }
        c.st.eud_fields168=false;
        reject96([&]{c.eud95_write(address,uint32_t(-378));},"Legacy engine accepted newly supported negative HP");
        reject96([&]{c.eud95_write(shields,uint32_t(-4*256));},"Legacy engine accepted newly supported negative shields");
        c.st.eud_fields168=true;
        for(uint32_t rawMaximum:{0x7fffffffu,0xffffffffu}) {
            c.eud95_write(maximum,rawMaximum);
            reject96([&]{c.eud95_write(address,uint32_t(-379*256));},"Unsafe maxHP-minus-negative difference was accepted");
            check96(u->hp.raw_value==-378*256,"Unsafe maximum-HP rejection mutated current HP");
        }
        c.eud95_write(maximum,1700u*256u);
        for(int i=0;i<4;++i)step_orders168();
        check96(!c.unit_dying(u)&&u->sprite&&u->hp.raw_value<0&&u->shield_points.raw_value<0,"Negative map control did not remain live after stepping");
        const int32_t checkpointHP=u->hp.raw_value,checkpointShields=u->shield_points.raw_value;
        c.current_selection_clear();c.current_selection_add(u);c.center_on(u->position);render89();
        check96(u->hp.raw_value==checkpointHP&&u->shield_points.raw_value==checkpointShields,"Rendering changed negative control HP/shields");
        auto saved=network?net_save():save_game();const auto atSave=world_bytes89();
        std::vector<uint64_t> hashes;
        for(int i=0;i<8;++i){step_orders168();hashes.push_back(sync89());}
        if(network)net_restore(saved);else restore_game(saved);
        compare_world89(atSave,"Signed HP native/network restore differs");
        u=find89(UnitTypes::Hero_Devouring_One,0);
        check96(u&&u->hp.raw_value==checkpointHP&&u->shield_points.raw_value==checkpointShields,"Signed HP/shields restore lost live control values");
        for(int i=0;i<8;++i){step_orders168();check96(sync89()==hashes[i],"Signed HP saved continuation diverged");}
    }
}
static std::vector<unsigned> free_order168() {
    std::vector<unsigned> indices;for(const auto& u:g_ui->st.units_container.free_list)indices.push_back(u.index);return indices;
}
static void removed_order168(const std::string& map) {
    open_orders168(map);auto& c=*g_campaign;c.eud95_initialize();
    auto* u=find89(UnitTypes::Terran_Marine,0);check96(u,"Missing removal control unit");
    const unsigned index=u->index;const uint32_t address=c.eud95_unit_pointer(u)+0x4c;
    c.kill_unit(u);bool recycled=false;
    for(int frame=0;frame<180&&!recycled;++frame) {
        step_orders168();for(const auto& free:c.st.units_container.free_list)if(&free==u){recycled=true;break;}
    }
    // Network checkpoints are allowed only between complete four-frame turns.
    while(net_remaining)step_orders168();
    check96(recycled&&c.st.units_container.try_get(index)==u&&u->unit_id_generation,"Natural death did not recycle a previously-used CUnit");
    uint32_t word=0xffffffffu;check96(c.eud95_read_unit_dword(address,word)&&word==0,"Free record order DWORD is not canonical zero");
    const auto world=world_bytes89();const auto free=free_order168();const auto hash=sync89();const auto size=c.st.units_container.size;
    check96(c.eud95_write_unit_dword(address,0,0xff00u),"Exact repeated Die clear rejected the recycled record");
    compare_world89(world,"Exact recycled-order clear mutated the world");
    check96(sync89()==hash&&free_order168()==free&&c.st.units_container.size==size,"Exact recycled-order clear changed hash or free-list order");
    // The new case is precisely an unchanged order-byte clear, not a writable
    // free record. Owner/order-state/full-word stores and revival remain invalid.
    for(auto invalid:std::array<std::pair<uint32_t,uint32_t>,5>{{{unsigned(Orders::Stop)<<8,0xff00u},
            {unsigned(Orders::PlayerGuard)<<8,0xff00u},{1,0xffu},{0,0xffffu},{0,0xffffffffu}}})
        check96(!c.eud95_write_unit_dword(address,invalid.first,invalid.second),"Free-record mutation or broad no-op was admitted");
    c.st.eud_fields168=false;
    check96(!c.eud95_write_unit_dword(address,0,0xff00u),"Legacy engine accepted the new recycled-order no-op");
    c.st.eud_fields168=true;
    unsigned virgin=0;while(virgin<1700&&c.st.units_container.try_get(virgin))++virgin;
    check96(virgin<1700,"Fixture has no unallocated classic CUnit slot");
    check96(!c.eud95_write_unit_dword(c.eud95_unit_base+virgin*c.eud95_unit_stride+0x4c,0,0xff00u),
            "Repeated clear allocated or accepted a virgin CUnit slot");
    const unit_t* unused=nullptr;
    for(const auto& freeRecord:c.st.units_container.free_list)if(!freeRecord.unit_id_generation){unused=&freeRecord;break;}
    check96(unused,"Fixture has no allocated but never-used free record");
    check96(!c.eud95_write_unit_dword(c.eud95_unit_base+unused->index*c.eud95_unit_stride+0x4c,0,0xff00u),
            "Repeated clear accepted an allocated never-used free record");
    compare_world89(world,"Rejected free/virgin-record writes mutated the world");
    check96(free_order168()==free&&c.st.units_container.size==size,"Rejected free/virgin writes changed pool allocation/order");
    auto restored=net_save();net_restore(restored);
    check96(c.eud95_write_unit_dword(address,0,0xff00u),"Network save lost previously-used free-record admission");
    compare_world89(world,"Restored recycled-order clear changed world state");
    check96(free_order168()==free&&c.st.units_container.size==size,"Restored recycled clear changed pool allocation/order");
    // The public VM route must also finish without retaining a read shadow.
    const auto writes=c.st.eud95.writes;c.eud95_write(address,0,0xff00u);
    check96(c.st.eud95.writes==writes+1&&c.eud95_read_shadow.empty()&&free_order168()==free,
            "Routed repeated clear retained a shadow or touched the free list");
}
static void continuation_orders168(const std::string& map,bool network,unsigned profile) {
    open_orders168(map,network,true,profile);std::vector<uint64_t> hashes;std::vector<uint8_t> saved,atSave;
    for(int frame=0;frame<96;++frame) {
        if(frame==8){auto* u=find89(UnitTypes::Terran_Marine,0);uint32_t id=g_ui->get_unit_id(u).raw_value;
            g_ui->cmds.select(&id,1);g_ui->cmds.order(Orders::Move,xy(768,256),0,false);}
        step_orders168();hashes.push_back(sync89());
        if(frame==31){saved=network?net_save():save_game();atSave=world_bytes89();}
    }
    check96(g_campaign->st.current_minerals[0]>0&&g_campaign->game_st.order_weapon168[113]==27,
            "Authored field/session gate did not execute");
    const auto final=world_bytes89(),replay=native_replay::save();
    if(network)net_restore(saved);else restore_game(saved);compare_world89(atSave,"Orders168 save checkpoint differs");
    while(g_ui->st.current_frame<96){int frame=g_ui->st.current_frame;step_orders168();check96(sync89()==hashes[frame],"Orders168 save continuation diverged");}
    compare_world89(final,"Orders168 final saved world differs");
    for(int viewer:{-1,0,1}) {
        if(!network&&viewer==1)continue;
        open_orders168(map,network,true,profile);native_replay::open(replay.data(),replay.size());native_replay::set_view(viewer);
        for(int frame=0;frame<96;++frame){step_orders168();check96(sync89()==hashes[frame],"Orders168 authored replay/viewpoint diverged");}
    }
}
int main(int argc,char** argv) {try {
    std::cout<<std::unitbuf;check96(argc==3,"Usage native-eud-orders168 CORE FIXTURES");core89(argv[1]);
    const std::string root=argv[2],fields=root+"/orders168-fields.scx",authored=root+"/orders168-authored.scx";
    defaults_orders168(root+"/orders168-ordinary.scx");fields_orders168(fields);
    session_orders168(fields,root+"/orders168-readonly.scx");signed_hp168(fields);removed_order168(fields);consumers_orders168(authored);
    for(unsigned profile:{1u,2u})for(bool network:{false,true})continuation_orders168(authored,network,profile);
    close_game();std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks96<<",\"columns\":3,\"exposedEntries\":188,\"atomicRejection\":true,\"ordinaryActionSpellConsumers\":3,\"readonlyNativeHeader\":true,\"signedCounters\":2,\"recycledOrderClear\":true,\"saveModes\":2,\"replayFrames\":960}\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks96<<" checks: "<<e.what()<<'\n';return 1;}}
