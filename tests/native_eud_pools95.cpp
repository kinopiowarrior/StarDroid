// Exact historical unlimiter layouts, live allocation, save, replay and render.
#define main retained_integration89_main
#include "native_ums_integration89.cpp"
#undef main
#include "eud_pools_render95.inc"
#include "eud_pool_save_guards95.inc"

static uint32_t pool_read95(uint32_t address){uint32_t value=0;need89(g_ui->eud95_read_pool_dword(address,value),"Pool memory read rejected");return value;}
static void pool_put95(uint32_t address,uint32_t value){need89(g_ui->eud95_write_pool_dword(address,value),"Pool memory write rejected");}
static void wait_pools95(){for(unsigned frame=0;frame<8&&!g_ui->st.eud95.pools[3].count;++frame)native_step();
    need89(g_ui->st.eud95.pools[3].count==65536&&g_campaign->deaths[0][227]==1,"Authored pool initialization did not finish");}

template<typename Pool>static void exhaust95(unsigned kind,Pool& pool){
    const auto descriptor=g_ui->st.eud95.pools[kind];const auto layout=eud95_pool_layout95(kind);
    using T=typename std::remove_reference<decltype(pool.free_list.front())>::type;
    std::vector<T*> objects;objects.reserve(layout.count);
    const auto before=sync89();size_t available=range_size(pool.free_list);
    need89(available>layout.count-100&&available<=layout.count+layout.classic_size,"Replacement capacity retained discarded free slots");
    auto* first=pool.top();auto* last=&pool.free_list.back();
    need89(pool_read95(layout.head)==g_ui->eud95_pool_pointer(kind,pool,first),"Pool head does not address native free object");
    need89(pool_read95(layout.tail)==g_ui->eud95_pool_pointer(kind,pool,last),"Pool tail does not address native free object");
    while(auto* object=pool.top()){
        need89(pool.try_get(object->index)==object,"Expanded object index lost identity");objects.push_back(object);pool.pop();
    }
    need89(objects.size()==available&&pool_read95(layout.head)==0&&pool_read95(layout.tail)==0,"Expanded native pool did not exhaust at its exact limit");
    for(auto* object:objects)pool.free_list.push_back(*object);
    need89(pool.top()==first&&&pool.free_list.back()==last&&sync89()==before,"Returning expanded free slots changed identity or order");
    uint32_t value=123;
    need89(g_ui->eud95_read_pool_dword(g_ui->eud95_pool_pointer(kind,pool,first),value)&&value==0,"Replacement first.prev is not a live null link");
    need89(!g_ui->eud95_read_pool_dword(descriptor.base+12,value),"Unknown live pool payload was read as stale STR bytes");
    bool rejected=false;try{pool_put95(descriptor.base+12,123);}catch(const std::exception&){rejected=true;}
    need89(rejected,"Unknown live pool payload write was silently accepted");
    rejected=false;try{pool_put95(layout.head,descriptor.base);}catch(const std::exception&){rejected=true;}
    need89(rejected,"Second free-list replacement was silently accepted");
}

static void direct95(const std::string& map){
    map89(map);auto* marine=find89(UnitTypes::Terran_Marine,0);need89(marine&&marine->sprite,"Pool fixture has no original sprite");
    auto marineId=g_ui->get_unit_id(marine);auto* originalSprite=marine->sprite;auto originalPointer=g_ui->eud95_sprite_pointer(originalSprite);
    auto* originalOrder=g_ui->create_order(g_ui->get_order_type(Orders::Stop),order_target_t());
    need89(originalOrder&&originalOrder->index<2000,"Could not reserve an active original order");
    wait_pools95();
    g_ui->st.orders_container.push(originalOrder);
    auto orderRoot=pool_read95(0x64b2e0u);
    auto originalOrderPointer=pool_read95(orderRoot+4);
    need89(originalOrderPointer==(g_ui->st.updated_rules198?0x6416a0u:0x38000000u)+uint32_t(originalOrder->index)*20&&pool_read95(originalOrderPointer)==orderRoot,
        "A returned original order has no dereferenceable virtual free link");
    need89(marine->sprite==originalSprite&&g_ui->eud95_sprite_pointer(originalSprite)==originalPointer,"Pool replacement moved an active original object");
    need89(eud95_validate_pools95(g_ui->st.eud95),"Installed pool descriptors are not valid for save");
    need89(g_ui->st.bullets_container.allocation_limit==8292&&g_ui->st.sprites_container.allocation_limit==70536&&
        g_ui->st.images_container.allocation_limit==75536&&g_ui->st.orders_container.allocation_limit==69536,"Exact replacement capacity is incorrect");
    for(unsigned kind=0;kind<4;++kind){auto& p=g_ui->st.eud95.pools[kind];auto l=eud95_pool_layout95(kind);
        need89(g_ui->eud95_pool_contains(p.base,l.count*l.stride)&&g_ui->eud95_pool_contains(p.base-1,2),"Live pool range interception is incomplete");
        need89(!g_ui->eud95_pool_contains(p.base-1,1)||kind>0,"Pool range escaped its lower boundary");
        auto candidate=g_ui->st.eud95;candidate.pools[kind].count--;
        need89(!eud95_validate_pools95(candidate),"Malformed saved pool count accepted");
    }
    exhaust95(0,g_ui->st.bullets_container);exhaust95(1,g_ui->st.sprites_container);exhaust95(2,g_ui->st.images_container);exhaust95(3,g_ui->st.orders_container);
    // Read-only initializer bytes remain fixed even after STR retargeting.
    auto oldStringPointer=g_ui->st.eud95.str_pointer;g_ui->st.eud95.str_pointer+=4;
    need89(eud95_validate_pools95(g_ui->st.eud95),"Text-pointer retarget changed the physical pool allocation");g_ui->st.eud95.str_pointer=oldStringPointer;
    const auto oldCount=g_ui->st.active_bullets_size;pool_put95(0x64debc,80);
    need89(!g_ui->create_bullet(g_ui->get_weapon_type(WeaponTypes::Halo_Rockets),marine,marine->sprite->position,0,direction_t()),"Halo bullet threshold ignored virtual bullet count");
    pool_put95(0x64debc,79);auto* halo=g_ui->create_bullet(g_ui->get_weapon_type(WeaponTypes::Halo_Rockets),marine,marine->sprite->position,0,direction_t());
    need89(halo&&pool_read95(0x64debc)==80&&g_ui->st.active_bullets_size==oldCount+1,"Creating Halo bullet did not advance the authored counter");
    auto* normal=g_ui->create_bullet(g_ui->get_weapon_type(WeaponTypes::Gauss_Rifle),marine,marine->sprite->position,0,direction_t());
    need89(normal&&pool_read95(0x64debc)==81,"Halo-specific limit incorrectly blocked an ordinary bullet");
    for(auto* bullet:{halo,normal}){g_ui->destroy_sprite(bullet->sprite);bullet->sprite=nullptr;state_functions::execute_movement_struct move;g_ui->bullet_state_dying(bullet,move);}
    need89(pool_read95(0x64debc)==79&&g_ui->st.active_bullets_size==oldCount,"Deleting native bullets did not decrement virtual count");
    pool_put95(0x64debc,40);auto saved=save_game();auto hash=sync89();pool_put95(0x64debc,123);
    restore_game(saved);need89(sync89()==hash&&pool_read95(0x64debc)==40,"Save did not restore pool descriptors, free lists and bullet count");
    marine=g_ui->get_unit(marineId);need89(marine&&g_ui->eud95_sprite_pointer(marine->sprite)==originalPointer,"Original sprite identity changed after pool save restoration");
    pool_save_guards95(saved,unsigned(marine->sprite->index));
    render_pools95();
    std::cout<<"PASS exact four native replacement pools,204800-slot exhaustion/refill, original identities, live memory links, Halo counter, explicit unknown fields and partial-block save\n";
}

static void malformed95(const std::string& map){
    map89(map);g_campaign->eud95_initialize();auto& e=g_ui->st.eud95;
    // Obtain the actual initializer address from its unmodified first action.
    const auto& bytes=e.triggers;need89(bytes.size()>=2408,"Missing pool initialization trigger image");
    auto word=[&](size_t at){return uint32_t(bytes[at])|(uint32_t(bytes[at+1])<<8)|(uint32_t(bytes[at+2])<<16)|(uint32_t(bytes[at+3])<<24);};
    const uint32_t head=word(8+320+20);const uint32_t tail=head+(8192-1)*112;
    auto set=[&](uint32_t address,uint32_t value){size_t at=address-0x191943c8u;need89(at+4<=e.strings.size(),"Malformed pool fixture address out of bounds");for(unsigned b=0;b<4;++b)e.strings[at+b]=uint8_t(value>>(8*b));};
    set(head,0);set(tail+4,0);set(head+12,0x1234);
    const auto size=g_ui->st.bullets_container.size,limit=g_ui->st.bullets_container.allocation_limit;
    bool rejected=false;try{pool_put95(0x64eed8,head);pool_put95(0x64eedc,tail);}catch(const std::exception&){rejected=true;}
    need89(rejected&&!e.pools[0].count&&g_ui->st.bullets_container.size==size&&g_ui->st.bullets_container.allocation_limit==limit,"Malformed pool changed the native allocator");
    rejected=false;try{g_ui->eud95_finish_pool_writes();}catch(const std::exception&){rejected=true;}need89(rejected,"Incomplete replacement survived a trigger pass boundary");
    std::cout<<"PASS malformed layout rejected before native replacement and incomplete initialization rejected at pass boundary\n";
}
static void replay95(const std::string& map){
    map89(map);std::vector<uint64_t> hashes;std::vector<uint8_t> saved;
    for(unsigned frame=0;frame<48;++frame){native_step();hashes.push_back(sync89());if(frame==7)saved=save_game();}
    auto expected=world_bytes89();auto replay=native_replay::save();native_replay::open(replay.data(),replay.size());
    for(unsigned frame=0;frame<48;++frame){native_step();need89(sync89()==hashes[frame],"Expanded-pool replay diverged");}compare_world89(expected,"Expanded-pool final replay world differs");
    map89(map);restore_game(saved);for(unsigned frame=8;frame<48;++frame)native_step();compare_world89(expected,"Expanded-pool save continuation differs");
    std::cout<<"PASS authored pool-trigger48-frame exact replay and40-frame save continuation\n";
}
int main(int argc,char** argv){try{need89(argc==4,"usage native_eud_pools95 DATA MAP LEGACY_MAP");core89(argv[1]);direct95(argv[2]);malformed95(argv[2]);replay95(argv[2]);replay95(argv[3]);close_game();std::cout<<"PASS EUD95 pools; checks="<<checks89<<"\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
