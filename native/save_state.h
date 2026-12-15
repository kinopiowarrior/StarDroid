#pragma once
// Portable snapshot schema 67 (also reads schemas 1 through 66). Never persist process pointers, STL storage or padding.
// Pools are allocated before references are decoded; intrusive list order and free
// slot generations are retained because both affect deterministic continuation.
#include <unordered_map>
#include <unordered_set>
#include <type_traits>
#include <limits>
namespace native_save {
using namespace bwgame;
constexpr size_t MAX_BYTES=64*1024*1024;
inline void check(bool v,const char* why="Invalid saved game") {if(!v)throw std::runtime_error(why);}
inline uint64_t hash_bytes(const void* data,size_t n,uint64_t h=14695981039346656037ull) {
    auto p=static_cast<const uint8_t*>(data);while(n--) {h^=*p++;h*=1099511628211ull;}return h;
}
template<class C> uint64_t hash(const C& v,uint64_t h=14695981039346656037ull) {return hash_bytes(v.data(),v.size()*sizeof(v[0]),h);}
// Retired external-bot fields stay reserved for schema 1/2 decoding.
struct HostState {int bot_slot=-1;bool bot_enabled=false;unsigned bot_frame=0;std::array<std::vector<uint8_t>,4> turns;};
template<class T> struct Table {
    std::vector<const T*> items{nullptr};std::unordered_map<const T*,uint64_t> ids;
    void add(const T* p) {ids.emplace(p,items.size());items.push_back(p);}
    uint64_t id(const T* p) {if(!p)return 0;auto i=ids.find(p);check(i!=ids.end(),"Unregistered reference in saved game");return i->second;}
};
struct Codec {
    uint64_t version=67;
    bool use_retail_rules222=false;
    bool use_retail_rules223=false;
    bool use_retail_rules224=false;
    bool use_retail_rules225=false;
    bool use_retail_rules226=false;
    bool use_retail_rules227=false;
    bool use_retail_rules228=false;
    bool use_retail_rules229=false;
    bool use_retail_rules230=false;
    bool use_retail_rules231=false;
    bool use_retail_rules232=false;
    bool use_retail_rules233=false;
    bool use_retail_rules234=false;
    bool use_retail_rules235=false;
    bool use_retail_rules236=false;
    bool use_retail_rules237=false;
    bool use_retail_rules238=false;
    bool use_retail_rules239=false;
    bool use_retail_rules240=false;
    bool use_retail_rules241=false;
    bool use_retail_rules242=false;
    bool use_retail_rules243=false;
    bool use_retail_rules244=false;
    bool use_retail_rules245=false;
    bool use_retail_rules246=false;
    bool use_retail_rules247=false;
    bool use_retail_rules248=false;
    bool use_retail_rules249=false;
    bool use_retail_rules251=false;
    bool use_retail_rules253=false;
    std::unordered_set<size_t> referenced_slots251;
    bool reading;std::vector<uint8_t>& bytes;size_t pos=0;state& st;
    std::array<uint8_t,999> image_palette_baseline104{};bool image_palette_ready104=false;
    template<class C> void set_image_palette_baseline104(const C& types) {
        check(types.size()==image_palette_baseline104.size(),"Saved image palette baseline changed size");
        for(size_t i=0;i<types.size();++i)image_palette_baseline104[i]=uint8_t(types[i].color_shift);
        image_palette_ready104=true;
    }
    std::array<uint32_t,228> unit_layout_flags{};bool unit_layout_ready=false;
    template<class C> void set_unit_layout_baseline(const C& types) {
        check(types.size()==unit_layout_flags.size(),"Saved unit layout baseline changed size");
        for(size_t i=0;i<types.size();++i)unit_layout_flags[i]=uint32_t(types[i].flags);
        unit_layout_ready=true;
    }
    uint32_t saved_unit_layout_flags(const unit_type_t* type) const {
        if(!reading||!st.game->eud_enabled95)return uint32_t(type->flags);
        const unsigned index=unsigned(type->id);
        check(unit_layout_ready&&index<unit_layout_flags.size(),"Missing saved unit layout baseline");
        auto found=st.eud95.dat_overrides.find(0x664080u+index*4u);
        return found==st.eud95.dat_overrides.end()?unit_layout_flags[index]:found->second;
    }
    Codec(bool r,std::vector<uint8_t>& b,state& s):reading(r),bytes(b),st(s) {}
    template<class T> std::enable_if_t<std::is_integral<T>::value> io(T& v) {
        if(reading) {check(pos+8<=bytes.size(),"Truncated saved game");uint64_t n=0;for(int k=0;k<8;k++)n|=uint64_t(bytes[pos++])<<(8*k);
            if constexpr(std::is_signed<T>::value) {int64_t z=static_cast<int64_t>(n);check(z>=std::numeric_limits<T>::min()&&z<=std::numeric_limits<T>::max());v=T(z);}
            else {check(n<=uint64_t(std::numeric_limits<T>::max()));v=T(n);}
        } else {check(bytes.size()+8<=MAX_BYTES,"Saved game is too large");uint64_t n=uint64_t(v);for(int k=0;k<8;k++)bytes.push_back(uint8_t(n>>(8*k)));}
    }
    template<class T> std::enable_if_t<std::is_enum<T>::value> io(T& v) {int n=int(v);io(n);if(reading)v=T(n);}
    // Legacy snapshots use the classic 11-bit index / 5-bit generation encoding.
    // Decode after all pool generations have arrived; preserve stable physical
    // indices and recover the full generation rather than silently aliasing it.
    std::vector<uint32_t*> legacy_ids;
    uint32_t migrate_id(uint32_t raw) {
        check(raw<=65535,"Invalid legacy unit reference");classic_unit_id old{uint16_t(raw)};
        if(!old.index())return 0;check(old.index()<=1700,"Invalid legacy unit index");
        auto* u=st.units_container.try_get(old.index()-1);
        if(!u||(u->unit_id_generation&31)!=old.generation())return 0;
        return unit_id(old.index(),u->unit_id_generation&((1u<<unit_id::generation_bits)-1)).raw_value;
    }
    void migrate_ids(){if(reading&&version<=5){for(auto* id:legacy_ids)*id=migrate_id(*id);legacy_ids.clear();}}
    template<class T> void io(unit_id_t<T>& v) {
        io(v.raw_value);
        if(reading&&version<=5)legacy_ids.push_back(&v.raw_value);
        else check(v.raw_value<=0x7fffffffu&&v.index()<=3400,"Invalid unit reference");
    }
    template<class T> auto io(T& v)->decltype((void)v.raw_value) {io(v.raw_value);}
    template<class C> void migrate_cache(C& cache) {
        if(!reading||version>5)return;C converted;
        for(auto& x:cache){auto id=migrate_id(x.first);if(id)converted.emplace(id,x.second);}cache=std::move(converted);
    }
    template<class C> void migrate_set(C& cache) {
        if(!reading||version>5)return;C converted;
        for(auto x:cache){auto id=migrate_id(x);if(id)converted.insert(id);}cache=std::move(converted);
    }
    template<class T> void io(xy_t<T>& v) {fields(v.x,v.y);}
    template<class T> void io(rect_t<T>& v) {fields(v.from,v.to);}
    template<class A,class B> void io(std::pair<A,B>& v) {fields(v.first,v.second);}
    template<class T,size_t N> void io(std::array<T,N>& v) {for(auto& x:v)io(x);}
    template<class T,size_t N> void io(T (&v)[N]) {for(auto& x:v)io(x);}
    template<class T,class I,size_t N> void io(type_indexed_array<T,I,N>& v) {for(auto& x:v)io(x);}
    size_t count(size_t n,size_t limit=1000000) {io(n);check(n<=limit,"Saved game collection is too large");if(reading)check(n<=bytes.size()-pos);return n;}
    template<class C> void sequence(C& v,size_t max=1000000) {size_t n=count(v.size(),max);if(reading)v.resize(n);for(auto& x:v)io(x);}
    template<class T,class A> void io(std::vector<T,A>& v) {sequence(v);}
    // EUD string/program sections can span several MB. Preserve their bytes
    // directly; the historical integral codec would expand each byte to8.
    void packed_bytes(std::vector<uint8_t>& v,size_t limit=32u*1024*1024) {
        size_t n=count(v.size(),limit);
        if(reading) {
            check(pos<=bytes.size()&&n<=bytes.size()-pos,"Truncated EUD memory in saved game");
            v.assign(bytes.begin()+pos,bytes.begin()+pos+n);pos+=n;
        } else {
            check(n<=MAX_BYTES-bytes.size(),"Saved game is too large");
            bytes.insert(bytes.end(),v.begin(),v.end());
        }
    }
    template<size_t N> void packed_bytes(std::array<uint8_t,N>& v) {
        if(reading) {
            check(pos<=bytes.size()&&N<=bytes.size()-pos,"Truncated EUD text in saved game");
            std::copy_n(bytes.begin()+pos,N,v.begin());pos+=N;
        } else {
            check(N<=MAX_BYTES-bytes.size(),"Saved game is too large");
            bytes.insert(bytes.end(),v.begin(),v.end());
        }
    }
    void memory_words(std::unordered_map<uint32_t,uint32_t>& v,size_t limit) {
        size_t n=count(v.size(),limit);
        if(reading) {
            v.clear();for(size_t i=0;i<n;++i){uint32_t address=0,value=0;fields(address,value);check(v.emplace(address,value).second,"Duplicate saved EUD memory word");}
        } else {
            std::vector<uint32_t> addresses;addresses.reserve(v.size());
            for(const auto& word:v)addresses.push_back(word.first);std::sort(addresses.begin(),addresses.end());
            for(auto address:addresses){io(address);io(v.at(address));}
        }
    }
    template<class T,class A> void io(std::deque<T,A>& v) {sequence(v);}
    template<class T,size_t N> void io(static_vector<T,N>& v) {sequence(v,N);}
    template<class T,class A> void io(circular_vector<T,A>& v) {size_t n=count(v.size());if(reading){v.clear();for(size_t i=0;i<n;i++){T x{};io(x);v.push_back(x);}}else for(auto& x:v)io(x);}
    template<class C,class A> void io(std::basic_string<char,C,A>& v) {size_t n=count(v.size());if(reading){check(n<=bytes.size()-pos);v.assign(reinterpret_cast<const char*>(bytes.data()+pos),n);pos+=n;}else {check(bytes.size()+n<=MAX_BYTES);bytes.insert(bytes.end(),v.begin(),v.end());}}
    template<class K,class V,class H,class E,class A> void io(std::unordered_map<K,V,H,E,A>& v) {size_t n=count(v.size());if(reading){v.clear();for(size_t i=0;i<n;i++){K k{};V x{};fields(k,x);check(v.emplace(k,std::move(x)).second);}}else {std::vector<K> keys;for(auto& x:v)keys.push_back(x.first);std::sort(keys.begin(),keys.end());for(auto k:keys){io(k);io(v.at(k));}}}
    template<class K,class H,class E,class A> void io(std::unordered_set<K,H,E,A>& v) {size_t n=count(v.size());if(reading){v.clear();for(size_t i=0;i<n;i++){K k{};io(k);check(v.insert(k).second);}}else {std::vector<K> keys(v.begin(),v.end());std::sort(keys.begin(),keys.end());for(auto k:keys)io(k);}}
    template<class... T> void fields(T&... v) {(io(v),...);}
#define TABLE(T,N) Table<T> N; Table<T>& table(const T*) {return N;}
    TABLE(unit_t,units) TABLE(bullet_t,bullets) TABLE(sprite_t,sprites) TABLE(image_t,images) TABLE(order_t,orders)
    TABLE(path_t,paths) TABLE(thingy_t,thingies) TABLE(creep_life_t::entry,creep)
    TABLE(unit_type_t,unitTypes) TABLE(weapon_type_t,weaponTypes) TABLE(upgrade_type_t,upgradeTypes) TABLE(tech_type_t,techTypes)
    TABLE(flingy_type_t,flingyTypes) TABLE(sprite_type_t,spriteTypes) TABLE(image_type_t,imageTypes) TABLE(order_type_t,orderTypes)
    TABLE(grp_t,grps) TABLE(iscript_t::script,scripts) TABLE(regions_t::region,regions) TABLE(trigger,triggers)
#undef TABLE
    template<class T> const eud_pool95_descriptor* eud_pool() const {
        if constexpr(std::is_same<T,bullet_t>::value)return &st.eud95.pools[0];
        if constexpr(std::is_same<T,sprite_t>::value)return &st.eud95.pools[1];
        if constexpr(std::is_same<T,image_t>::value)return &st.eud95.pools[2];
        if constexpr(std::is_same<T,order_t>::value)return &st.eud95.pools[3];
        return nullptr;
    }
    template<class T> void io(T*& v) {
        auto& t=table(v);uint64_t id=reading?0:t.id(v);io(id);check(id<t.items.size(),"Invalid saved game reference");
        if constexpr(std::is_same<T,bullet_t>::value||std::is_same<T,sprite_t>::value||std::is_same<T,image_t>::value||std::is_same<T,order_t>::value)
            if(id)check(!eud95_pool_retired95(*eud_pool<T>(),t.items[id]->index),"Saved game references a retired EUD pool slot");
        if(reading)v=const_cast<T*>(t.items[id]);
    }
    template<class T,class F,std::pair<T*,T*> T::* M> void io(intrusive_list<T,F,M>& v) {
        auto& references=table(static_cast<const T*>(nullptr));size_t n=0;
        if(!reading) {
            std::unordered_set<const T*> seen;
            for(auto it=v.begin();it!=v.end();++it) {
                // Check the address before iterator++ follows its link. EUD
                // layout edits can expose an uninitialized union list, and a
                // corrupted/cyclic list must fail instead of dereferencing it.
                const T* p=it.operator->();
                check(p&&references.ids.count(p)&&seen.insert(p).second,"Invalid live list in saved game");
                check(++n<references.items.size(),"Saved game list exceeds its object pool");
            }
        }
        n=count(n,references.items.size()-1);
        if(reading) {v.clear();std::unordered_set<T*> seen;for(size_t i=0;i<n;i++){T* p=nullptr;io(p);check(p&&seen.insert(p).second,"Invalid saved game list");v.push_back(*p);}}
        else for(auto& x:v){T* p=&x;io(p);}
    }
    template<class C> void register_values(const C& c) {for(auto& x:c)table(&x).add(&x);}
    template<class T,size_t N,size_t G,size_t C,size_t L> void pool_header(object_container<T,N,G,C,L>& p) {
        if(version>=6)io(p.allocation_limit);else if(reading)p.allocation_limit=C;
        const auto* extended=eud_pool<T>();const bool installed=extended&&extended->count;
        const bool replay_capacity159=version>=24&&st.game->remastered_replay159&&
            st.units_container.allocation_limit==3400&&std::is_same<T,bullet_t>::value&&p.allocation_limit==400;
        check(installed?(version>=8&&st.game->eud_enabled95&&p.allocation_limit==L+extended->count)
                       :(p.allocation_limit==C||p.allocation_limit==L||replay_capacity159),"Invalid saved object capacity");
        size_t n=p.size;io(n);check(n<=p.allocation_limit&&(n%G==0||n==p.allocation_limit),"Invalid saved object allocation");
        check(!installed||n==p.allocation_limit,"Incomplete saved EUD replacement pool");
        if(reading)while(p.size<n)p.grow(false);
        check(p.size==n,"Saved object allocation changed shape");
        for(size_t offset=0;offset<p.size;++offset) {auto& x=p.list[offset/G][offset%G];
            if constexpr(std::is_same<T,unit_t>::value)if(reading){auto index=x.index;memset(&x,0,sizeof(x));new (&x)unit_t();x.index=index;}
            table(&x).add(&x);
        }
    }
    template<class T,size_t N,size_t G,size_t C,size_t L> void pool_data(object_container<T,N,G,C,L>& p) {
        io(p.free_list);std::unordered_set<const T*> free;for(auto& x:p.free_list)free.insert(&x);
        const auto* extended=eud_pool<T>();
        for(size_t offset=0;offset<p.size;++offset) {auto& x=p.list[offset/G][offset%G];
            const bool retired=extended&&eud95_pool_retired95(*extended,x.index);
            check(!retired||!free.count(&x),"Retired EUD slot appears in the active free list");
            // A recycled unit's generation remains significant even while free.
            if constexpr(std::is_same<T,unit_t>::value)io(x.unit_id_generation);
            if(!retired&&!free.count(&x))io(x);
            // The active sprites have already been decoded. Preserve only
            // those free image records still named by a primary slot.
            if constexpr(std::is_same<T,image_t>::value) {
                if(version>=65 && free.count(&x) && referenced_slots251.count(x.index)) {
                    io(x);
                    check(x.index==p.index_for(offset) && !x.grp && x.image_type,
                        "Invalid retired primary image");
                }
            }
            if constexpr(std::is_same<T,bullet_t>::value) {
                if (version>=65 && use_retail_rules251 && !st.game->eud_enabled95 && free.count(&x))
                    fields(x.current_speed,x.velocity,x.current_velocity_direction,
                           x.desired_velocity_direction,x.move_target.pos,x.next_movement_waypoint);
            }
            if constexpr(std::is_same<T,unit_t>::value)if(free.count(&x)) {
                if(version>=14)fields(x.secondary_order_type,x.secondary_order_position101,x.secondary_order_state,x.current_build_unit);
                else if(reading){x.secondary_order_type=nullptr;x.secondary_order_position101=0;x.secondary_order_state=0;x.current_build_unit=nullptr;}
                // Non-shielded allocations retain the previous occupant's rate.
                // Preserve it while free so later EUD CUnit reads and saves
                // match uninterrupted slot reuse. Older saves omitted it.
                if(version>=19)io(x.shield_construction_rate);
                else if(reading)x.shield_construction_rate={};
                // The next unit can inherit the free mover's velocity, old
                // destination and waypoint. Older pools were zeroed by pool_header.
                if(version>=61 && use_retail_rules246 && !st.game->eud_enabled95) {
                    fields(x.current_speed,x.velocity,x.current_velocity_direction,
                           x.desired_velocity_direction,x.move_target.pos,x.next_movement_waypoint,
                           x.repulse_flags,x.repulse_direction,x.repulse_index,
                           x.next_hit_near_target_position_index,x.air_strength,x.ground_strength);
                    check(x.repulse_flags>=0 && x.repulse_flags<=255 &&
                          x.repulse_index<st.game->repulse_field_width*st.game->repulse_field_height &&
                          x.next_hit_near_target_position_index>=0 && x.next_hit_near_target_position_index<=13,
                          "Invalid saved unit pool state");
                }
            }
            check(x.index==p.index_for(offset),"Saved object index does not match its allocation slot");
        }
    }
    template<class T,class A> void list_header(std::list<T,A>& v) {size_t n=count(v.size(),20000);if(reading)v.resize(n);register_values(v);}
    void references() {
        auto& g=*st.game;auto& a=*st.global;
        register_values(g.unit_types.vec);register_values(g.weapon_types.vec);register_values(g.upgrade_types.vec);register_values(g.tech_types.vec);
        // Transient replay snapshots may hold the private empty-site type.
        if (g.tournament247) table(&g.canceled_site247).add(&g.canceled_site247);
        register_values(g.flingy_types.vec);register_values(g.sprite_types.vec);register_values(g.image_types.vec);register_values(a.order_types.vec);register_values(a.grps);
        // unordered_map iteration order must never define on-disk references.
        std::vector<unsigned> keys;for(auto& x:a.iscript.scripts)keys.push_back(x.first);std::sort(keys.begin(),keys.end());for(auto k:keys)scripts.add(&a.iscript.scripts.at(k));
        register_values(g.regions.regions);register_values(g.triggers);
        pool_header(st.units_container);pool_header(st.bullets_container);pool_header(st.sprites_container);pool_header(st.images_container);pool_header(st.orders_container);
        list_header(st.paths);list_header(st.thingies);register_values(st.creep_life.entry_container);
    }
    void io(player_t& v) { fields(v.controller,v.race,v.force,v.color,v.initially_active,v.victory_state); }
    void io(running_trigger::action& v) { fields(v.flags); }
    void io(running_trigger& v) { fields(v.actions,v.t,v.flags,v.current_action_index); }
    void io(location& v) { fields(v.area,v.elevation_flags);if(version>=8)io(v.string_index);else if(reading)v.string_index=0; }
    void io(eud_pool95_descriptor& v) {
        fields(v.base,v.count,v.pending_head,v.pending_tail);sequence(v.retired_indices,10000);
    }
    void io(eud_state95& v) {
        fields(v.initialized,v.cp,v.str_pointer,v.current,v.owner);
        packed_bytes(v.strings,eud_string_bytes_limit103);packed_bytes(v.triggers);
        fields(v.heads,v.tails);memory_words(v.dat_overrides,65536);memory_words(v.scratch,version>=12?eud_scratch_limit99:8);
        if(reading&&version<12)for(const auto& word:v.scratch)
            check(word.first>=0x51a280u&&word.first<0x51a2e0u&&(word.first-0x51a280u)%12==0,"Invalid legacy saved scratch address");memory_words(v.button_words,version>=10?3566:750);
        if(reading&&version<10)for(const auto& word:v.button_words)
            check(!(word.first&3u)&&word.first>=0x5187e8u&&word.first<0x5193a0u,"Invalid legacy saved button address");memory_words(v.requirement_words,1352);
        fields(v.pools,v.bullet_count_bias);
        fields(v.reads,v.writes,v.executed,v.payload_executed,v.memory_hash);
        if(version>=9) {
            memory_words(v.graphics_words96,4096);
            for(auto& row:v.text_bytes96)packed_bytes(row);
            io(v.text_index96);
            fields(v.stat_text_pointer96,v.stat_text_extent96);memory_words(v.stat_text_words96,262144);
            io(v.ai_script_pointers96);memory_words(v.ai_script_words96,524288);
            for(auto& row:v.player_names96)packed_bytes(row);
            packed_bytes(v.legacy_locations96);
            io(v.text_deadlines96);
        } else if(reading) {
            v.graphics_words96.clear();v.text_bytes96={};v.text_index96={};
            v.stat_text_pointer96=0x73000000u;v.stat_text_extent96=0;v.stat_text_words96.clear();
            v.ai_script_pointers96={{0x74000000u,0x74100000u}};v.ai_script_words96.clear();
            v.player_names96={};
            v.legacy_locations96={};
            v.text_deadlines96={};
        }
        if(version>=10) { memory_words(v.terrain_words97,262144);fields(v.speed_intervals97,v.legacy_tech_flags97,v.portrait_init_words97,v.game_brightness97); }
        else if(reading) {v.terrain_words97.clear();v.speed_intervals97={{167,111,83,67,56,48,42}};v.legacy_tech_flags97=st.game->eud_enabled95;v.portrait_init_words97={{0x00110026u,0x0000003cu}};v.game_brightness97=31;}
        if(version>=11){fields(v.iscript_pointer98,v.iscript_extent98);memory_words(v.iscript_words98,262144);}
        else if(reading){v.iscript_pointer98=0x75000000u;v.iscript_extent98=0;v.iscript_words98.clear();}
        if(version>=12)fields(v.timing_profile99,v.provider_rate99);
        else if(reading){v.timing_profile99=0;v.provider_rate99=eud_provider_rate_default99;}
        if(version>=14) {
            fields(v.archive_changed101,v.archive_links101);
            check(eud_archive_list101::canonical(v.archive_links101,v.archive_changed101),"Invalid saved EUD archive order");
            memory_words(v.minimap_words101,28);
        } else if(reading) {v.archive_changed101=false;v.archive_links101={};v.minimap_words101.clear();}
        if(version>=16)io(v.damage_factors103);
        else if(reading)v.damage_factors103=eud_damage_defaults103;
        if(version>=15) {
            memory_words(v.repulse_unused_words102,0x7240u/4u);
            memory_words(v.presentation_words102,14);
        } else if(reading) {v.repulse_unused_words102.clear();v.presentation_words102.clear();}
        if(version>=16)packed_bytes(v.screen_redraw_tiles103);
        else if(reading)v.screen_redraw_tiles103={};
        if(version>=17){packed_bytes(v.pause_remaining104);io(v.game_paused104);}
        else if(reading){v.pause_remaining104=eud_pause104::defaults;v.game_paused104=false;}
        if(version>=18)fields(v.drop_last_closed105,v.drop_remaining105);
        else if(reading){v.drop_last_closed105=eud_drop105::initial_last;v.drop_remaining105=eud_drop105::initial_remaining;}
        if(version>=19)fields(v.options109,v.recovered109,v.last_recovery_kind109,v.last_recovery_address109,v.repulse_layout109);
        else if(reading){v.options109=v.recovered109=v.last_recovery_kind109=v.last_recovery_address109=0;v.repulse_layout109=0;}
        if (version >= 29) fields(v.first_recovery_frame195, v.first_recovery_kind195, v.first_recovery_address195);
        else if (reading) {
            v.first_recovery_frame195 = -1;
            v.first_recovery_kind195 = v.first_recovery_address195 = 0;
        }
        check(eud109_valid_options(v),"Invalid saved EUD recovery settings");
    }
    void io(tile_t& v) { fields(v.visible,v.explored,v.flags); }
    void io(target_t& v) { fields(v.pos,v.unit); }
    void io(iscript_state_t& v) {
        fields(v.current_script,v.program_counter,v.return_address,v.animation,v.wait);
        if(version>=11)fields(v.raw_header98,v.raw_mode98);
        else if(reading){v.raw_header98=v.current_script?v.current_script->raw_header98:0;v.raw_mode98=false;}
    }
    void io(image_t& v) {
        fields(v.index,v.image_type,v.modifier,v.frame_index_offset,v.flags,v.offset,v.iscript_state,v.frame_index_base,v.frame_index,v.grp,v.modifier_data1,v.modifier_data2,v.sprite,v.frozen_y_value);
        if(version>=64)io(v.pending_base249);
        else if(reading)v.pending_base249=0;
        if(version>=17)io(v.remap_palette104);
        else if(reading) {
            v.remap_palette104=0;
            if(v.modifier==9) {
                check(v.image_type&&image_palette_ready104,"Missing legacy image palette baseline");
                const unsigned image=unsigned(v.image_type->id);check(image<image_palette_baseline104.size(),"Invalid legacy image palette ID");
                const uint32_t address=0x669a40u+image;
                const auto saved=st.eud95.dat_overrides.find(address&~3u);
                v.remap_palette104=saved==st.eud95.dat_overrides.end()?image_palette_baseline104[image]:uint8_t(saved->second>>(8*(address&3u)));
            }
        }
    }
    void io(sprite_t& v) { fields(v.index,v.sprite_type,v.owner,v.selection_index,v.visibility_flags,v.elevation_level,v.flags,v.selection_timer,v.width,v.height,v.position,v.main_image,v.images);
        if(version>=65) {
            io(v.retired_primary251);
            if(v.retired_primary251) {
                const size_t slot=v.retired_primary251-1;
                check(st.images_container.try_get(slot) && !eud95_pool_retired95(st.eud95.pools[2],slot),
                    "Invalid primary image slot");
                referenced_slots251.insert(slot);
            }
        } else if(reading)v.retired_primary251=0;
    }
    void io(thingy_t& v) { fields(v.hp,v.sprite); }
    void io(flingy_t& v) { io(static_cast<thingy_t&>(v)); fields(v.move_target,v.next_movement_waypoint,v.next_target_waypoint,v.movement_flags,v.heading,v.flingy_turn_rate,v.next_velocity_direction,v.flingy_type,v.flingy_movement_type,v.position,v.exact_position,v.flingy_top_speed,v.current_speed,v.next_speed,v.velocity,v.flingy_acceleration,v.current_velocity_direction,v.desired_velocity_direction,v.order_signal); check(v.flingy_movement_type>=0&&v.flingy_movement_type<=255,"Invalid saved Flingy movement byte"); }
    void io(bullet_t& v) { io(static_cast<flingy_t&>(v)); fields(v.index,v.bullet_state,v.bullet_target,v.bullet_target_pos,v.weapon_type,v.remaining_time,v.hit_flags,v.remaining_bounces,v.owner,v.bullet_owner_unit,v.prev_bounce_unit,v.hit_near_target_position_index); }
    void io(order_target_t& v) { fields(v.position,v.unit,v.unit_type); }
    void io(order_t& v) { fields(v.index,v.order_type,v.target); }
    void io(path_t& v) { fields(v.delay,v.creation_frame,v.state_flags,v.long_path,v.full_long_path_size,v.short_path,v.current_long_path_index,v.current_short_path_index,v.source,v.destination,v.next,v.last_collision_unit,v.last_collision_speed,v.slide_free_direction);
        if(version>=65)io(v.retained_word251);
        else if(reading) v.retained_word251=v.short_path.size()>1 ? uint16_t(v.short_path[1].x) :
            uint16_t(!v.long_path.empty() && v.long_path.front() ? v.long_path.front()->index : 0);
    }
    void io(state_base_non_copyable::unit_finder_entry& v) { fields(v.u,v.value); }
    void io(action_state& v) { fields(v.player_id,v.actions_data_position,v.next_action_frame,v.selection,v.control_groups); }
    void io(campaign_ai::defence_alert& v) { fields(v.source,v.victim,v.wake,v.until); }
    void io(campaign_ai::request& v) { fields(v.type,v.amount,v.priority); }
    void io(campaign_ai::request_policy112& v) { fields(v.wanted_unit,v.default_build,v.farms_timing); }
    void io(campaign_ai::region_policy112& v) {
        fields(v.repeat_attacks,v.difficulty,v.default_min,v.max_force,v.target_expansion,
            v.attack_phase,v.attack_town,v.target_region,v.staging_region,v.started,v.last_progress,
            v.target,v.staging,v.target_unit);
    }
    void io(campaign_ai::region_state112& v) { fields(v.region,v.state,v.flags,v.last_scouted,v.detector); }
    void io(campaign_ai::assault158& v) {
        fields(v.target,v.target_unit,v.last_progress);sequence(v.units,1700);
        check(v.last_progress>=0&&!v.units.empty(),"Invalid saved AI assault");
    }
    void io(campaign_ai::supply_watch161& v) {
        fields(v.worker,v.type,v.position,v.target,v.last_progress);
    }
    void io(campaign_ai::airlift& v) { fields(v.transport,v.passengers,v.target,v.landing,v.phase,v.started,v.retry,v.build_type);check(v.phase>=0&&v.phase<=2&&(v.phase!=2||v.build_type>=0)&&v.build_type>=-1&&v.build_type<228&&v.passengers.size()<=8); }
    void io(campaign_ai::job256& v) {
        fields(v.type,v.priority,v.base,v.guard,v.amount,v.kind,v.region);
        check((v.kind==1 && v.region>=0 && size_t(v.region)<st.game->regions.regions.size()) ||
              (v.kind==2 && v.guard>=0) || v.kind==3 ||
              (v.kind==5 && v.type<61) || (v.kind==6 && v.type<44) || v.kind==7 || v.kind==8,
              "Invalid campaign production class");
        check(v.type>=0 && v.type<228 && v.priority>=0 && v.priority<=255 &&
              v.base>=0 && v.base<=16 && v.guard>=-1 && v.guard<249 &&
              v.amount>0 && v.amount<=255,"Invalid campaign production request");
    }
    void io(campaign_ai::resource_guard97& v) {
        fields(v.type,v.home,v.unit,v.producer,v.wake,v.deaths);
        if(version>=67)io(v.slot256);else if(reading)v.slot256=0;
    }
    void io(campaign_ai::reinforcement256& v) {
        fields(v.producer,v.slot,v.type,v.region);
        check(v.producer.raw_value && v.slot>=0 && v.slot<5 && (v.type==0 || v.type==32) &&
              v.region>=0 && size_t(v.region)<st.game->regions.regions.size(),"Invalid bunker reinforcement");
    }
    void io(campaign_ai::defence_training97& v) { fields(v.producer,v.unit,v.type); }
    void io(campaign_ai::defence_order97& v) { fields(v.type,v.category); }
    void io(campaign_ai::defence_region97& v) {
        fields(v.region,v.source,v.victim,v.wake,v.until);
        sequence(v.defenders,decltype(st.units_container)::maximum_size);
        sequence(v.training,decltype(st.units_container)::maximum_size);sequence(v.requests,40);
    }
    void io(campaign_ai::town& v) { fields(v.active,v.campaign,v.supply,v.center,v.builds,v.techs,v.upgrades,v.defence,v.wave,v.limits,v.nuke_rate,v.attackers,v.built,v.trained,v.attacks,v.orders,v.opcodes);if(version>=4)sequence(v.lifts,4);if(version>=6){sequence(v.workers,3400);fields(v.expansion_number,v.pending,v.old_peons);check(v.expansion_number>=0&&v.expansion_number<=255&&v.old_peons>=0&&v.old_peons<=255);}if(version>=9)io(v.defence_floor96);else if(reading)v.defence_floor96=v.defence;if(version>=21)sequence(v.player_needs112,100);else if(reading)v.player_needs112.clear();
        if(version>=38){
            sequence(v.research_order223,100);sequence(v.structures223,3400);fields(v.attacked223,v.resource_area223,v.worker_limit223);
            if(version>=40)io(v.mineral225);else if(reading)v.mineral225={};
            check(v.resource_area223>=0&&v.resource_area223<250,"Invalid resource area");
            for(auto entry:v.research_order223)check((entry>>8==1 && size_t(entry&255)<v.upgrades.size()) ||
                (entry>>8==2 && size_t(entry&255)<v.techs.size()),"Invalid scripted spending goal");
        } else if(reading){v.research_order223.clear();v.structures223.clear();v.attacked223=false;v.resource_area223=0;v.worker_limit223=0;}
    }
    void io(campaign_ai::thread& v) {
        fields(v.owner,v.pc,v.wake,v.file,v.calls,v.id,v.pos,v.done);if(version>=6)io(v.town_index);
        if(version>=20)io(v.kill_state111);else if(reading)v.kill_state111=0;
        if(version>=31)fields(v.script_area197,v.has_town197);
        check(v.kill_state111<=2,"Invalid saved AI thread kill state");
    }
    void io(campaign_ui::scenario_leaderboard& v) { fields(v.type,v.text,v.location,v.unit,v.goal,v.computers); }
    void io(play_ui::alert_t& v) { fields(v.unit,v.pos,v.ttl,v.kind); }
    void io(play_ui::log_msg& v) { fields(v.text,v.age); }
    void io(ui_functions::fog_snapshot_t& v) {
        io(v.valid);size_t n=count(v.images.size());if(reading)v.images.resize(n);
        if (version >= 38 && v.valid) {
            auto& seen = v.observed;
            fields(seen.type,seen.unit_type,seen.position,seen.owner,seen.color,seen.ramp,
                   seen.depth,seen.subject,seen.viewer,seen.hd_trusted,seen.click_size,v.anchor.index);
            check((!seen.type && !seen.unit_type) || (seen.type && seen.unit_type && seen.owner >= 0
                && seen.owner < 12 && seen.viewer >= 0 && seen.viewer < 8 && seen.color < 256
                && seen.position.x >= 0 && seen.position.y >= 0
                && size_t(seen.position.x/32) < st.game->map_tile_width
                && size_t(seen.position.y/32) < st.game->map_tile_height
                && v.anchor.index < decltype(st.sprites_container)::maximum_size),"Invalid remembered building appearance");
        } else if (reading) v.observed = {};
        // A cached pointer can refer to a since-freed/retired pool slot, so it
        // is derived presentation data rather than a persistent reference.
        for(auto& image:v.images){
            if(reading){io(image);image.sprite=nullptr;}
            else {auto saved=image;saved.sprite=nullptr;io(saved);}
        }
    }
    void io(game_load_functions::setup_info_t& v) { fields(v.create_melee_units_for_player,v.victory_condition,v.tournament_mode,v.starting_units,v.resource_type,v.starting_minerals,v.create_no_units);if(version>=6)io(v.extended_unit_limits); }
    void io(replay_saver_state& v) { fields(v.history,v.current_history_frame,v.current_actions_size,v.current_actions_size_index,v.current_actions_size_offset,v.random_seed,v.player_name,v.map_tile_width,v.map_tile_height,v.active_player_count,v.slot_count,v.game_speed,v.game_type,v.tileset,v.game_name,v.map_name,v.setup_info,v.players,v.player_names); if(version>=11)packed_bytes(v.host_name98); }
    void io(HostState& v) { fields(v.bot_slot,v.bot_enabled,v.bot_frame,v.turns); }
    void io(unit_t& v) {
        io(static_cast<flingy_t&>(v));
        fields(v.index,v.owner,v.order_type,v.order_state,v.order_unit_type,v.main_order_timer,v.ground_weapon_cooldown,v.air_weapon_cooldown,v.spell_cooldown,v.order_target);
        fields(v.shield_points,v.unit_type,v.subunit,v.order_queue,v.auto_target_unit,v.connected_unit,v.order_queue_count,v.order_process_timer,v.unknown_0x086,v.attack_notify_timer);
        fields(v.previous_unit_type,v.last_event_timer,v.last_event_color,v.rank_increase,v.kill_count,v.last_attacking_player,v.secondary_order_timer,v.user_action_flags,v.cloak_counter,v.movement_state);
        if(version>=65) {
            io(v.production_head251);
            check(v.production_head251<5,"Invalid production queue cursor");
        } else if(reading)v.production_head251=0;
        fields(v.build_queue,v.build_queue_limbo,v.energy,v.secondary_order_type,v.damage_overlay_state,v.hp_construction_rate,v.shield_construction_rate,v.remaining_build_time,v.previous_hp,v.loaded_units);
        fields(v.status_flags,v.carrying_flags,v.wireframe_randomizer,v.secondary_order_state,v.move_target_timer,v.detected_flags,v.current_build_unit,v.path,v.pathing_collision_counter,v.pathing_flags);
        fields(v.unused_0x106,v.is_being_healed,v.terrain_no_collision_bounds,v.remove_timer,v.defensive_matrix_hp,v.defensive_matrix_timer,v.stim_timer,v.ensnare_timer,v.lockdown_timer,v.irradiate_timer);
        fields(v.stasis_timer,v.plague_timer,v.storm_timer,v.irradiated_by,v.irradiate_owner,v.parasite_flags,v.cycle_counter,v.blinded_by,v.maelstrom_timer,v.acid_spore_count);
        fields(v.acid_spore_time,v.next_hit_near_target_position_index,v.air_strength,v.ground_strength,v.repulse_flags,v.repulse_direction,v.repulse_index,v.unit_finder_bounding_box,v.unit_finder_visited,v.unit_finder_index_from);
        fields(v.unit_finder_index_to);
        if (version >= 38) {
            io(v.military_home_region223);
            check(v.military_home_region223 == -1 || (v.military_home_region223 >= 0 &&
                size_t(v.military_home_region223) < st.game->regions.regions.size()), "Invalid military home region");
        } else if (reading) v.military_home_region223 = -1;
        if(version>=18)io(v.unused_0x08c105);else if(reading)v.unused_0x08c105=0;
        if(version>=27) {
            io(v.eud_buttonset169);
            const bool illusion_card = v.unit_type && (v.status_flags & unit_t::status_flag_hallucination)
                && (v.eud_buttonset169 == 244 || v.eud_buttonset169 == unsigned(v.unit_type->id));
            check(v.eud_buttonset169==0xffff || illusion_card || (st.eud_fields169 && st.game->eud_enabled95 && v.eud_buttonset169<250),
                "Invalid saved per-unit button set");
            check(!st.eud_fields169 || (v.unused_0x106>=0 && v.unused_0x106<=255),
                "Invalid saved CUnit scratch byte");
        } else if(reading)v.eud_buttonset169=0xffff;
        if(version>=7)io(v.map_owner);else if(reading)v.map_owner=0;
        check(v.map_owner==0||(v.map_owner>=12&&v.owner==11),"Invalid passive map-owner identity");
        check(v.unit_type && v.owner>=0 && v.owner<12 && v.order_type && v.secondary_order_type);
        state_functions f(st);
        // Candidate overlays arrive before unit pools. Optional payloads must
        // use that saved layout, not DAT flags from the discarded live future.
        const uint32_t layout=saved_unit_layout_flags(v.unit_type);
        auto has=[&](unit_type_t::flags_t flag){return (layout&uint32_t(flag))!=0;};
        if(f.unit_is_vulture(&v))io(v.vulture.spider_mine_count);
        if(f.unit_is(&v,UnitTypes::Protoss_Interceptor)||f.unit_is(&v,UnitTypes::Protoss_Scarab))fields(v.fighter.parent,v.fighter.is_outside);
        if(f.unit_is_carrier(&v)||f.unit_is_reaver(&v))fields(v.carrier.inside_units,v.carrier.outside_units,v.carrier.inside_count,v.carrier.outside_count);
        if(f.unit_is_special_beacon(&v))fields(v.beacon.unknown_00,v.beacon.unknown_04,v.beacon.flag_spawn_frame);
        if(f.unit_is_ghost(&v))io(v.ghost.nuke_dot);
        if(has(unit_type_t::flag_worker))fields(v.worker.powerup,v.worker.target_resource_position,v.worker.target_resource_unit,v.worker.repair_timer,v.worker.is_gathering,v.worker.resources_carried,v.worker.gather_target);
        if(has(unit_type_t::flag_building)) {
            fields(v.building.addon,v.building.addon_build_type,v.building.upgrade_research_time,v.building.researching_type,v.building.upgrading_type,v.building.larva_timer,v.building.is_landing,v.building.creep_timer,v.building.upgrading_level,v.building.rally);
        }
        if(has(unit_type_t::flag_resource)) {
            auto& res=v.building.resource;
            fields(res.resource_count,res.resource_iscript,res.is_being_gathered,res.gather_queue);
            if(version>=67)io(res.claimed256);else if(reading)res.claimed256=false;
        }
        if(f.unit_is(&v,UnitTypes::Zerg_Nydus_Canal))io(v.building.nydus.exit);
        if(f.unit_is(&v,UnitTypes::Protoss_Pylon))io(v.building.pylon.psi_field_sprite);
        if(f.unit_is(&v,UnitTypes::Terran_Nuclear_Silo))fields(v.building.silo.nuke,v.building.silo.ready);
        if(has(unit_type_t::flag_powerup))io(v.building.powerup.origin);
        if(f.unit_is_hatchery(&v))io(v.building.hatchery.larva_spawn_side_values);
        if(version>=18)fields(v.ctf_placed105,v.ctf_carrier105);
        else if(reading){v.ctf_placed105=false;v.ctf_carrier105=nullptr;}
        check(!v.ctf_placed105||f.unit_is_flag_beacon105(&v),"Saved CTF placement belongs to a non-beacon");
        check(!v.ctf_carrier105||f.unit_is(&v,UnitTypes::Powerup_Flag)||(version>=38 && f.campaign_carryable_powerup(&v)),"Saved carrier belongs to a non-carryable unit");
        if(version>=14)io(v.secondary_order_position101);
        else if(reading)v.secondary_order_position101=0;
    }
    void io(creep_life_t& v) {
        fields(v.recede_timer,v.check_dead_unit_timer);
        for(auto& e:v.entry_container)fields(e.tile_pos,e.n_neighboring_creep_tiles);
        // Clear every old head before installing links (constructor populates free_list).
        if(reading) {for(auto& l:v.lists)l.clear();v.free_list.clear();for(auto& l:v.table.buckets)l.clear();}
        fields(v.lists,v.lists_size,v.free_list,v.free_list_size,v.table.buckets);
    }
    void world() {
        // Decode virtual-pool descriptions before allocating their native
        // backing stores. Old schemas retain their original field order.
        if(version>=8){
            fields(st.eud95,st.eud_keys95,st.eud_key_pulses95,st.eud_cameras95,st.eud_supply_max95,st.eud_owner_aux95);
            check(eud95_validate_pools95(st.eud95,version>=32),"Invalid saved EUD replacement pool");
            if(!st.game->eud_enabled95)for(const auto& pool:st.eud95.pools)check(!pool.count,"Unexpected saved EUD replacement pool");
        }
        references();
        fields(st.update_tiles_countdown,st.order_timer_counter,st.secondary_order_timer_counter,st.current_frame,st.players,st.alliances,st.upgrade_levels,st.upgrade_upgrading);
        if(version>=55) {
            io(st.spell_wait_mask240);
            io(st.spell_owner240);
            io(st.spell_delay240);
            check(st.spell_owner240<8 && st.spell_delay240<=60,"Invalid AI timer");
        } else if(reading) {
            st.spell_wait_mask240=0; st.spell_owner240=0; st.spell_delay240=60;
        }
        if(version>=54)io(st.restoration_medic239);
        else if(reading)st.restoration_medic239={};
        if (version >= 38) {
            io(st.chase_clear_timer223);
            check(st.chase_clear_timer223 >= 1 && st.chase_clear_timer223 <= 301*7, "Invalid AI chase reset timer");
        }
        fields(st.tech_researched,st.tech_researching,st.unit_counts,st.completed_unit_counts,st.factory_counts,st.building_counts,st.non_building_counts,st.completed_factory_counts);
        fields(st.completed_building_counts,st.completed_non_building_counts,st.total_buildings_ever_completed,st.total_non_buildings_ever_completed,st.unit_score,st.building_score,st.supply_used,st.supply_available);
        fields(st.shared_vision,st.tiles,st.tiles_mega_tile_index,st.random_counts,st.total_random_counts,st.lcg_rand_state,st.last_error,st.trigger_timer);
        fields(st.running_triggers,st.trigger_wait_timers,st.trigger_waiting,st.active_orders_size,st.active_bullets_size,st.active_thingies_size,st.repulse_field,st.prev_bullet_heading_offset_clockwise);
        fields(st.current_minerals,st.current_gas,st.total_minerals_gathered,st.total_gas_gathered,st.recent_lurker_hits,st.recent_lurker_hit_current_index,st.creep_life,st.update_psionic_matrix);
        fields(st.disruption_webbed_units,st.cheats_enabled,st.cheat_operation_cwal,st.locations);
        pool_data(st.units_container);pool_data(st.bullets_container);pool_data(st.sprites_container);pool_data(st.images_container);pool_data(st.orders_container);
        for(auto& p:st.paths)io(p);for(auto& t:st.thingies)io(t);
        fields(st.visible_units,st.hidden_units,st.map_revealer_units,st.dead_units,st.player_units,st.cloaked_units,st.psionic_matrix_units,
            st.active_bullets,st.sprites_on_tile_line,st.free_paths,st.active_thingies,st.free_thingies,
            st.unit_finder_x,st.unit_finder_y,st.consider_collision_with_unit_bug,st.prev_bullet_source_unit);
        if(version>=13) {
            // Retail's independent flingy has one reusable slot. Dormant motion
            // values remain significant on reuse, so retain the complete record.
            fields(st.independent_flingy_active100,st.independent_flingy100.index,st.independent_flingy100);
            const auto& f=st.independent_flingy100;
            check(f.index==0&&f.move_target.unit==nullptr,"Invalid saved independent flingy target or slot");
            check(f.flingy_movement_type>=0&&f.flingy_movement_type<=255,"Invalid saved independent flingy movement type");
            check(st.independent_flingy_active100?bool(f.sprite&&f.flingy_type):f.sprite==nullptr,
                "Invalid saved independent flingy lifecycle");
            if(f.sprite) {
                for(auto& free:st.sprites_container.free_list)
                    check(&free!=f.sprite,"Independent flingy references a free sprite");
                std::unordered_set<const unit_t*> free_units;
                for(auto& free:st.units_container.free_list)free_units.insert(&free);
                for(const auto* unit:units.items)if(unit&&!free_units.count(unit)) {
                    check(unit->sprite!=f.sprite,"Independent flingy shares a unit sprite");
                    state_functions functions(st);
                    if(functions.unit_is(unit,UnitTypes::Protoss_Pylon))
                        check(unit->building.pylon.psi_field_sprite!=f.sprite,"Independent flingy shares a psi sprite");
                }
                for(auto* bullet:ptr(st.active_bullets))
                    check(bullet->sprite!=f.sprite,"Independent flingy shares a bullet sprite");
                for(auto* thingy:ptr(st.active_thingies))
                    check(thingy->sprite!=f.sprite,"Independent flingy shares a static sprite");
            }
        } else if(reading) {
            st.independent_flingy_active100=false;st.independent_flingy100={};
        }
        if(version>=14) {
            io(st.eud_chat_mode101);
            for(size_t owner=0;owner<st.eud_chat_mode101.size();++owner) {
                const auto mode=st.eud_chat_mode101[owner];
                check(mode<=(version>=18?4:2),"Invalid saved EUD chat mode");
                check(!mode||(st.game->eud_enabled95&&st.players[owner].controller==player_t::controller_occupied&&(!st.players[owner].victory_state||st.players[owner].victory_state==4)),
                    "Saved EUD chat mode has no active participant");
            }
        } else if(reading) st.eud_chat_mode101={};
        if(version>=18) {
            for(auto& pointer:st.eud_pointer105) {
                fields(pointer.flags,pointer.x,pointer.y);
                check(eud_mouse105::valid(pointer),"Invalid saved EUD pointer state");
                check(st.game->eud_enabled95||eud_mouse105::empty(pointer),"Unexpected saved EUD pointer state");
            }
        } else if(reading) st.eud_pointer105={};
        if(version>=18)io(st.eud_chat_recipients105);
        else if(reading)st.eud_chat_recipients105.fill(255);
        if(version>=18)for(unsigned owner=0;owner<8;++owner){
            auto& q=st.eud_command_buffers105[owner];fields(q.bytes,q.used);
            check(eud_commands105::valid(q),"Invalid saved EUD command buffer");
            check(st.game->eud_enabled95||eud_commands105::empty(q),"Unexpected saved EUD command buffer");
            check(!q.used||(st.players[owner].controller==player_t::controller_occupied&&(!st.players[owner].victory_state||st.players[owner].victory_state==4)),"Saved EUD command buffer has no active player");
        }else if(reading)st.eud_command_buffers105={};
        check(st.current_frame>=0 && st.tiles.size()==st.game->map_tile_width*st.game->map_tile_height);
        check(st.recent_lurker_hit_current_index<st.recent_lurker_hits.size());
        migrate_ids();
    }
    void presentation(play_ui& u,campaign_ui* c) {
        fields(u.my_player,u.my_race,u.spectator,u.competitive,u.campaign_control_lock,u.campaign_speech_muted,u.sound_rotation,u.ack_unit);
        if(version>=24)fields(u.observer159,u.observer_view159);
        else if(reading){u.observer159=false;u.observer_view159=-1;}
        fields(u.ack_count,u.screen_pos,u.fog_player,u.current_selection,u.current_action_state,u.groups,u.outgoing,u.test_instant);
        fields(u.outcome,u.score_killed,u.score_razed,u.score_lost,u.score_buildings_lost,u.score_kills,u.score_razings,u.alerts);
        if(version>=38)io(u.minimap_blinks223);
        if(version>=39){
            io(u.notice_dot_until224);
            auto now=std::chrono::steady_clock::now();
            auto left=std::chrono::duration_cast<std::chrono::milliseconds>(u.transmission_focus_until224-now).count();
            uint32_t remaining=uint32_t(std::clamp<int64_t>(left,0,UINT32_MAX));
            io(remaining);
            if(reading)u.transmission_focus_until224=now+std::chrono::milliseconds(remaining);
        } else if(reading)u.transmission_focus_until224={};
        fields(u.last_event_pos,u.have_last_event,u.last_life,u.last_stim,u.announced,u.ready_notifications,u.last_ready_sound,u.last_ready_type);
        fields(u.events_seeded,u.msg_log,u.player_had_units,u.player_eliminated,u.alert_cooldown,u.event_tick,u.advisor_queue,u.technology_notifications);
        if(version>=40)io(u.warned_dot225);
        else if(reading) {
            u.warned_dot225.clear();
            for(auto& a:u.alerts)a.ttl=std::clamp((a.ttl+5)/6,1,20);
            for(auto* dots:{&u.minimap_blinks223,&u.notice_dot_until224})
                for(auto& dot:*dots)dot.second=u.event_tick+std::clamp(dot.second-st.current_frame,0,20);
        }
        if(version>=38)io(u.regional_warning_until223);
        else if(reading)u.alert_cooldown=std::min(100,u.alert_cooldown);
        fields(u.rescue_notifications,u.last_rescue_sound);sequence(u.fog_snapshots,decltype(st.sprites_container)::maximum_size);
        if (version >= 38) {
            size_t n=count(u.detached_fog223.size(),decltype(st.sprites_container)::maximum_size);
            if (reading) {
                u.detached_fog223.clear();
                for (size_t i=0;i<n;++i) {
                    ui_functions::fog_snapshot_t snap{};
                    io(snap);
                    check(snap.valid && snap.observed.unit_type, "Invalid detached fog picture");
                    auto key=u.fog_key223(snap.observed);
                    check(u.detached_fog223.emplace(key,std::move(snap)).second,"Duplicate fog location");
                }
            } else for (auto& entry:u.detached_fog223) io(entry.second);
        }
        fields(u.rep,u.rep_on);
        if(version>=4)sequence(u.pending_larva_morphs,12);
        if(c) {
            fields(c->units_paused,c->objectives,c->countdown_ms,c->timer_paused,c->deaths,c->scores,c->counted_deaths,c->switches);
            fields(c->kills,c->events,c->towns,c->threads,c->spawned,c->ai_actions,c->ai_error,c->ai_trace);
            fields(c->ai_clock,c->ai_random);
            if(version>=38) {
                fields(c->script_return223,c->next_town_update223,c->town_update_owner223);
                check(c->script_return223>=0 && c->next_town_update223>=0 && c->town_update_owner223>=0 && c->town_update_owner223<8);
            } else if(reading){c->script_return223=0;c->next_town_update223=61;c->town_update_owner223=0;}
            if (version >= 39) {
                fields(c->readiness224, c->watched_areas224);
                for (auto flags : c->readiness224) check((flags & ~7u) == 0, "Invalid AI readiness flags");
                for (auto& detached : c->detached_town_units224) sequence(detached, 3400);
            } else if (reading) {
                c->readiness224 = {};
                c->watched_areas224 = {};
                c->detached_town_units224 = {};
            }
            if(version>=36)io(c->last_nuke_seconds221);else if(reading)c->last_nuke_seconds221={};
            if(version>=35)io(c->hard_campaign_ai217);
            else if(reading)c->hard_campaign_ai217=false;
            if(version>=20)io(c->generic_targets111);else if(reading)c->generic_targets111={};
            if(version>=2)io(c->defence_alerts);
            if(version>=6){for(auto& row:c->extra_towns)sequence(row,version>=38?100:16);io(c->wide_placement);}
            if(version>=21) {
                io(c->request_policies112);
                for(auto& pending:c->pending_spending112)sequence(pending,63);
                io(c->region_policy112s);
                for(auto& regions:c->regions112)sequence(regions,st.game->regions.regions.size());
            } else if(reading) {
                c->request_policies112={};c->pending_spending112={};c->region_policy112s={};c->regions112={};
                for(unsigned owner=0;owner<8;++owner) {
                    bool campaign=c->towns[owner].campaign;
                    for(const auto& town:c->extra_towns[owner])campaign=campaign||town.campaign;
                    c->region_policy112s[owner].difficulty=campaign?1:0;
                }
            }
            if(version>=23) {
                for(auto& owner:c->assaults158) {
                    const size_t n=count(owner.size(),1700);
                    if(reading)owner.resize(n);
                    size_t units=0;
                    for(auto& assault:owner) {
                        io(assault);units+=assault.units.size();
                        check(units<=1700,"Too many saved AI assault units");
                    }
                }
            } else if(reading) {
                // Older versions had no separate record for a launched wave.
                // Keep their current active wave and migrate only the new list.
                c->assaults158={};
            }
            if(version>=25) {
                io(c->supply_recovery161);
                for(auto& watches:c->supply_watches161)sequence(watches,1700);
            } else if(reading) {
                // Ordinary old saves adopt the current recovery policy, with
                // no elapsed stall time invented from an earlier session.
                c->supply_recovery161=true;c->supply_watches161={};
            }
            c->ai_validate_requests112();c->ai_validate_regions112(use_retail_rules224);c->ai_validate_assaults158();
            c->ai_validate_supply_watches161();
            if(version>=8) {
                io(c->transports_off95);
                fields(c->eud95_camera_baseline_valid,c->eud95_camera_baseline_owner,
                       c->eud95_camera_baseline_origin,c->eud95_camera_baseline_size);
                check(!c->eud95_camera_baseline_valid||(c->eud95_camera_baseline_owner>=0&&c->eud95_camera_baseline_owner<8),"Invalid saved EUD camera collector owner");
            } else if(reading) {
                c->transports_off95.fill(false);c->eud95_camera_baseline_valid=false;
                c->eud95_camera_baseline_owner=-1;c->eud95_camera_baseline_origin={};c->eud95_camera_baseline_size={};
            }
            if(version>=9)io(c->defence_lists96);else if(reading)c->defence_lists96={};
            if(version>=67) {
                for(auto& q:c->jobs256)sequence(q,63);
                for(auto& q:c->reinforcements256)sequence(q,1700*5);
            } else if(reading){c->jobs256={};c->reinforcements256={};}
            if(version>=10) {
                fields(c->defence_scripted97,c->panic_blocks97);
                for(auto& regions:c->defence_regions97)sequence(regions,st.game->regions.regions.size());
                for(auto& guards:c->resource_guards97)sequence(guards,249);
            } else if(reading) {
                // Validate the exact old representation before migrating its
                // permanent quota projection into threat-driven composition.
                c->ai_validate_defence96();c->defence_regions97={};c->defence_scripted97={};c->panic_blocks97={};c->resource_guards97={};
                for(unsigned owner=0;owner<8;++owner) {
                    for(const auto& list:c->defence_lists96[owner])for(auto type:list)
                        if(type)c->defence_scripted97[owner]=true;
                    c->ai_project_defence96(int(owner));
                }
            }
            if(reading){c->ai_validate_defence97();c->ai_validate_guards97();}
            for(auto* list:{&c->threads,&c->spawned})for(auto& thread:*list)check(thread.owner>=0&&thread.owner<8&&thread.town_index>=0&&size_t(thread.town_index)<=c->extra_towns[thread.owner].size(),"Invalid saved AI town");
            if(version>=5)fields(c->use_map_settings,c->network_scenario,c->timer_visible,c->scenario_boards,c->scenario_objectives,c->scenario_speech_muted,c->scenario_paused_frames);
            else if(reading) {
                check(u.my_player>=0&&u.my_player<8,"Invalid saved player slot");
                c->timer_visible=c->timer_visible||c->countdown_ms>0;
                c->scenario_objectives[u.my_player]=c->objectives;
                c->scenario_speech_muted[u.my_player]=u.campaign_speech_muted;
            }
            if(version>=20) {
                fields(c->scenario_center_active111,c->scenario_center_pending111,c->scenario_center_owner111,
                    c->scenario_center_target111,c->scenario_center_accel111,c->scenario_center_phase111);
                if(version>=21)fields(c->scenario_center_node112,c->scenario_center_list_owner112,c->scenario_center_action112);
                else if(reading){c->scenario_center_node112=0;c->scenario_center_list_owner112=-1;c->scenario_center_action112=0;}
                check(c->scenario_center_valid111(),"Invalid saved UMS Center View state");
            } else if(reading) {
                c->scenario_center_active111=c->scenario_center_pending111=false;c->scenario_center_owner111=-1;
                c->scenario_center_target111={};c->scenario_center_accel111=c->scenario_center_phase111=0;
                c->scenario_center_node112=0;c->scenario_center_list_owner112=-1;c->scenario_center_action112=0;
                // Old ordinary saves did not record camera207 or viewport
                // dimensions. Interpret their saved origin in the fixed
                // classic viewport; never consult an uninitialized candidate
                // renderer or the loading phone's size.
                if(c->scenario_camera_recording111()&&u.my_player>=0&&u.my_player<8) {
                    c->st.eud_cameras95[u.my_player]=c->eud95_classic_camera95(u.screen_pos+xy(320,200));
                    c->eud95_camera_baseline_valid=false;
                }
            }
        }
        migrate_ids();migrate_cache(u.last_life);migrate_cache(u.last_stim);migrate_cache(u.announced);
        if(c)migrate_set(c->counted_deaths);
        if(reading) {
            // Initial replay/lobby roster is independently EUD-readable. Extra
            // neutral slots retain raw authored byte255, not a player-only enum.
            for(const auto& player:u.rep.players)
                check(int(player.controller)>=0&&int(player.controller)<=255&&int(player.race)>=0&&int(player.race)<=255
                    &&player.force>=0&&player.force<=255&&player.color>=0&&player.color<=255,"Invalid saved initial player roster");
            u.ensure_sprite_ui_capacity95();
        }
        check(u.my_player>=0&&u.my_player<8&&int(u.my_race)>=0&&int(u.my_race)<3);
        check(u.observer_view159>=-1&&u.observer_view159<8,"Invalid saved observer viewpoint");
        if(u.observer159) {
            check(u.spectator&&c&&!c->use_map_settings&&!c->network_scenario&&!u.game_st.eud_enabled95,"Invalid saved observer mode");
            for(int p=0;p<8;++p)check(st.players[p].controller!=player_t::controller_occupied,"Observer match contains a human combatant");
            check((u.observer_players159()&(u.observer_players159()-1u))!=0,"Observer match needs two initial combatants");
            check(u.observer_view159<0||(u.observer_players159()&(1u<<u.observer_view159)),"Observer viewpoint has no player");
            check(u.fog_player==u.observer_view159&&u.outgoing.empty()&&!u.test_instant,"Saved observer controls are inconsistent");
        }else check(u.observer_view159==-1,"Unexpected observer viewpoint");
    }
};
inline uint64_t assets_signature(play_ui& ui,campaign_ui* campaign,uint64_t version=67) {
    auto& g=ui.global_st;uint64_t h=hash(ui.rep_map);h=hash(g.units_dat,h);h=hash(g.weapons_dat,h);h=hash(g.upgrades_dat,h);h=hash(g.techdata_dat,h);
    // Derived missing-attack instructions append to the compiled program.
    // The original bytes below retain their full fingerprint, including the
    // header. Excluding only the synthetic suffix keeps prior saves readable.
    size_t words=g.empty_attack245?g.empty_attack245:g.iscript.program_data.size();
    h=hash_bytes(g.iscript.program_data.data(),words*sizeof(g.iscript.program_data[0]),h);
    h=hash(g.tileset_vf4.at(ui.game_st.tileset_index),h);h=hash(g.tileset_cv5.at(ui.game_st.tileset_index),h);
    // Schema11 exposes the exact imported iscript bytes through the EUD ABI.
    if(version>=11)h=hash(g.iscript.raw_data98,h);
    // Only maps using the legacy-data ramp fallback get a new terrain identity.
    // Ordinary maps retain their exact pre-94 signature and older save support.
    if(ui.game_st.terrain_compat94_used) {
        static constexpr uint8_t terrainRecipeVersion[]={'T','9','4',1};
        h=hash_bytes(terrainRecipeVersion,sizeof terrainRecipeVersion,h);
    }
    // Old saves contain cached tiles and path regions from the old fallback.
    // Only maps selecting the new definitions receive a different identity.
    if(ui.game_st.terrain_compat110_used) {
        static constexpr uint8_t terrainRecipeVersion110[]={'T','1','1','0',1};
        h=hash_bytes(terrainRecipeVersion110,sizeof terrainRecipeVersion110,h);
    }
    if(ui.game_st.eud_enabled95) {
        static constexpr uint8_t eudRecipeVersion[]={'E','9','5',1};
        h=hash_bytes(eudRecipeVersion,sizeof eudRecipeVersion,h);
        h=hash(ui.game_st.eud_archive95,h);
        // Mutable archive search makes map resource bytes observable. Schema14
        // binds the complete original archive; older signatures remain exact.
        if(version>=14){
            const uint64_t identity=ui.game_st.eud_archive_content_hash101;uint8_t bytes[8];
            for(unsigned i=0;i<8;++i)bytes[i]=uint8_t(identity>>(8*i));h=hash_bytes(bytes,sizeof bytes,h);
        }
        const uint8_t expansion=ui.game_st.eud_expansion95?1:0;
        h=hash_bytes(&expansion,sizeof expansion,h);
        // Immutable original DAT identity, independent of this map's mutable
        // Flingy overlays and of host pointers, padding or native byte order.
        auto scalar=[&](uint32_t value){uint8_t bytes[4];for(unsigned i=0;i<4;++i)bytes[i]=uint8_t(value>>(8*i));h=hash_bytes(bytes,sizeof bytes,h);};
        // These raw orders.dat bytes are now EUD-readable and writable through
        // per-map overlays. Bind their immutable imported values, preserving
        // the exact pre14 identity used by genuine older saves.
        if(version>=14) {
            scalar(uint32_t(g.order_types.vec.size()));
            for(const auto& order:g.order_types.vec) {
                scalar(uint8_t(order.targets_enemies));
                scalar(uint8_t(order.can_be_queued));
            }
        }
        // Schema26 admits these original order fields through map-local EUD
        // overlays. Old snapshots/replays keep their exact earlier signature.
        if(version>=26) {
            scalar(0x4f524431u);scalar(uint32_t(g.order_types.vec.size()));
            for(const auto& order:g.order_types.vec) {
                scalar(uint8_t(order.weapon));scalar(uint8_t(order.tech_type));
                scalar(uint8_t(order.animation));
            }
        }
        // CImage frame interpretation uses the exact original GRP source,
        // including complete height-zero headers beyond its declared table.
        // Preserve historical signatures; derived lookup caches are excluded.
        if(version>=18){
            scalar(0x494d4735u);scalar(uint32_t(g.grps.size()));
            for(size_t index=0;index<g.grps.size();++index){
                const auto& source=g.grps[index].source_bytes105;
                scalar(uint32_t(index));scalar(uint32_t(source.size()));h=hash(source,h);
            }
        }
        // The resource dialog is loaded before authored archive changes.
        // Schema15 binds that immutable origin; older signatures stay exact.
        if(version>=15&&campaign)scalar(campaign->eud102_resource_base102());
        scalar(uint32_t(g.flingy_types.vec.size()));
        for(const auto& f:g.flingy_types.vec) {
            scalar(uint32_t(SpriteTypes(f.sprite)));scalar(uint32_t(f.top_speed.raw_value));
            scalar(uint32_t(f.acceleration.raw_value));scalar(uint32_t(f.halt_distance.raw_value));
            scalar(uint32_t(f.turn_rate.raw_value));scalar(uint32_t(f.unused));scalar(uint32_t(f.movement_type));
        }
        if(version>=9) {
            scalar(uint32_t(g.sprite_types.vec.size()));
            for(const auto& s:g.sprite_types.vec) {
                scalar(uint32_t(ImageTypes(s.image)));scalar(uint32_t(s.health_bar_size));scalar(uint32_t(s.unk0));
                scalar(s.visible);scalar(uint32_t(s.selection_circle));scalar(uint32_t(s.selection_circle_vpos));
            }
            scalar(uint32_t(g.image_types.vec.size()));
            for(const auto& i:g.image_types.vec) {
                scalar(uint32_t(i.grp_filename_index));scalar(i.has_directional_frames);scalar(i.is_clickable);
                scalar(i.has_iscript_animations);scalar(i.always_visible);scalar(uint32_t(i.modifier));
                scalar(uint32_t(i.color_shift));scalar(uint32_t(i.iscript_id));scalar(uint32_t(i.shield_filename_index));
                scalar(uint32_t(i.attack_filename_index));scalar(uint32_t(i.damage_filename_index));
                scalar(uint32_t(i.special_filename_index));scalar(uint32_t(i.landing_dust_filename_index));scalar(uint32_t(i.lift_off_filename_index));
            }
        }
    }
    if(campaign)for(auto& b:campaign->scripts)h=hash(b,h);
    // Version8 identifies the exact older baseline. Version9 additionally
    // depends on the real GRP bytes exposed through the virtual graphics ABI.
    if(version>=9&&campaign&&ui.game_st.eud_enabled95) {
        for(const auto& bytes:campaign->eud96_graphics_assets96())h=hash(bytes,h);
        h=hash(campaign->eud96_stat_assets96(),h);
        for(const auto& bytes:campaign->eud96_terrain_assets96())h=hash(bytes,h);
        h=hash(campaign->eud96_network_assets96(),h);
    }
    return h;
}
inline void header(Codec& c,play_ui& ui,campaign_ui* campaign) {
    uint64_t magic=0x3156415357424f,version=c.version,signature=c.reading?0:assets_signature(ui,campaign,c.version);bool isCampaign=campaign;
    c.fields(magic,version,signature,isCampaign);
    check(magic==0x3156415357424f&&(version>=1&&version<=67),"Unsupported saved game version");
    check(version>=8||!ui.game_st.eud_enabled95,"This save predates EUD support; start a new match.");
    check(version>=7||!ui.game_st.terrain_compat94_used,
        "This save predates this map's terrain fix; start a new match.");
    c.version=version;
    if(!c.reading)c.use_retail_rules222=ui.game_st.retail_parity222;
    if(version>=37)c.io(c.use_retail_rules222);
    if(!c.reading)c.use_retail_rules223=ui.game_st.retail_parity223;
    if(version>=38)c.io(c.use_retail_rules223);
    if(!c.reading)c.use_retail_rules224=ui.game_st.retail_parity224;
    if(version>=39)c.io(c.use_retail_rules224);
    if(!c.reading)c.use_retail_rules225=ui.game_st.retail_parity225;
    if(!c.reading)c.use_retail_rules226=ui.game_st.retail_parity226;
    if(!c.reading)c.use_retail_rules227=ui.game_st.retail_parity227;
    if(!c.reading)c.use_retail_rules228=ui.game_st.retail_parity228;
    if(!c.reading)c.use_retail_rules229=ui.game_st.retail_parity229;
    if(!c.reading)c.use_retail_rules230=ui.game_st.retail_parity230;
    if(!c.reading)c.use_retail_rules231=ui.game_st.retail_parity231;
    if(!c.reading)c.use_retail_rules232=ui.game_st.retail_parity232;
    if(!c.reading)c.use_retail_rules233=ui.game_st.retail_parity233;
    if(!c.reading)c.use_retail_rules234=ui.game_st.retail_parity234;
    if(!c.reading)c.use_retail_rules235=ui.game_st.retail_parity235;
    if(!c.reading)c.use_retail_rules236=ui.game_st.retail_parity236;
    if(!c.reading)c.use_retail_rules237=ui.game_st.retail_parity237;
    if(!c.reading)c.use_retail_rules238=ui.game_st.retail_parity238;
    if(!c.reading)c.use_retail_rules239=ui.game_st.retail_parity239;
    if(!c.reading)c.use_retail_rules240=ui.game_st.retail_parity240;
    if(!c.reading)c.use_retail_rules241=ui.game_st.retail_parity241;
    if(!c.reading)c.use_retail_rules242=ui.game_st.retail_parity242;
    if(!c.reading)c.use_retail_rules243=ui.game_st.retail_parity243;
    if(!c.reading)c.use_retail_rules244=ui.game_st.retail_parity244;
    if(!c.reading)c.use_retail_rules245=ui.game_st.retail_parity245;
    if(!c.reading)c.use_retail_rules246=ui.game_st.retail_parity246;
    if(!c.reading)c.use_retail_rules247=ui.game_st.retail_parity247;
    if(!c.reading)c.use_retail_rules248=ui.game_st.retail_parity248;
    if(!c.reading)c.use_retail_rules249=ui.game_st.retail_parity249;
    if(!c.reading)c.use_retail_rules251=ui.game_st.retail_parity251;
    if(version>=40)c.io(c.use_retail_rules225);
    if(version>=41)c.io(c.use_retail_rules226);
    if(version>=42)c.io(c.use_retail_rules227);
    if(version>=43)c.io(c.use_retail_rules228);
    if(version>=44)c.io(c.use_retail_rules229);
    if(version>=45)c.io(c.use_retail_rules230);
    if(version>=46)c.io(c.use_retail_rules231);
    if(version>=47)c.io(c.use_retail_rules232);
    if(version>=48)c.io(c.use_retail_rules233);
    if(version>=49)c.io(c.use_retail_rules234);
    if(version>=50)c.io(c.use_retail_rules235);
    if(version>=51)c.io(c.use_retail_rules236);
    if(version>=52)c.io(c.use_retail_rules237);
    if(version>=53)c.io(c.use_retail_rules238);
    if(version>=54)c.io(c.use_retail_rules239);
    if(version>=55)c.io(c.use_retail_rules240);
    if(version>=56)c.io(c.use_retail_rules241);
    if(version>=57)c.io(c.use_retail_rules242);
    if(version>=58)c.io(c.use_retail_rules243);
    if(version>=59)c.io(c.use_retail_rules244);
    if(version>=60)c.io(c.use_retail_rules245);
    if(version>=61)c.io(c.use_retail_rules246);
    if(version>=62)c.io(c.use_retail_rules247);
    if(version>=63)c.io(c.use_retail_rules248);
    if(version>=64)c.io(c.use_retail_rules249);
    if(version>=65)c.io(c.use_retail_rules251);
    if(!c.reading)c.use_retail_rules253=ui.game_st.retail_parity253;
    if(version>=66)c.io(c.use_retail_rules253);
    else if(c.reading && campaign && campaign->ai_campaign_session137() && c.use_retail_rules224)
        c.use_retail_rules253=true; // Rescue older single-player campaign waits.
    bool heroes=version>=3?ui.game_st.hero_mode:false,teams=version>=3?ui.game_st.team_game:false;
    if(version>=3)c.fields(heroes,teams);
    check(heroes==ui.game_st.hero_mode&&teams==ui.game_st.team_game,"This save needs the same Hero Mode and team settings");
    if(version>=5) {
        bool ums=campaign&&campaign->use_map_settings,network=campaign&&campaign->network_scenario;
        const bool expectedUms=ums,expectedNetwork=network;c.fields(ums,network);
        check(ums==expectedUms&&network==expectedNetwork,"This save needs the same scenario and network mode");
    }
    if(version>=21) {
        bool melee=campaign&&campaign->melee_ai;
        int difficulty=melee?campaign->melee_ai_level:0;
        const bool expectedMelee=melee;const int expectedDifficulty=difficulty;
        c.fields(melee,difficulty);
        check(difficulty>=0&&difficulty<=3&&(!melee?difficulty==0:true),"Invalid saved CPU difficulty");
        check(melee==expectedMelee&&difficulty==expectedDifficulty,"This save needs the same CPU difficulty");
    } else {
        // Original is new in schema21; older snapshots never ran this policy.
        check(!campaign||!campaign->melee_ai||campaign->melee_ai_level!=3,
            "This save predates Original CPU difficulty; use its original match settings");
    }
    unsigned options=version>=22?ui.game_st.match_options113:0;
    if(version>=22)c.io(options);
    check(!(options&~15u)&&options==ui.game_st.match_options113,"This save needs the same Match Options");
    // This is metadata, not Codec::world(): genuine old world/checksum bytes
    // stay unchanged. During restore c.st is the isolated candidate, so an
    // invalid flag or a later validation failure cannot change the live ABI.
    if(version>=26)c.io(c.st.eud_fields168);
    else if(c.reading)c.st.eud_fields168=false;
    if(version>=27)c.io(c.st.eud_fields169);
    else if(c.reading)c.st.eud_fields169=false;
    if(version>=28)c.io(c.st.eud_fields171);
    else if(c.reading)c.st.eud_fields171=false;
    if(version>=30)c.io(c.st.updated_opponents196);
    else if(c.reading)c.st.updated_opponents196=false;
    if(version>=31)c.io(c.st.updated_rules197);
    else if(c.reading)c.st.updated_rules197=false;
    if(version>=32)c.io(c.st.updated_rules198);
    else if(c.reading)c.st.updated_rules198=false;
    if(version>=33)c.io(c.st.updated_rules200);
    // Land replacement applies to new input in a continued game. A replay
    // instead sets its own original rules before the map is initialized.
    else if(c.reading)c.st.updated_rules200=c.st.game->initial_rules200;
    if(version>=34)c.io(c.st.normal_waves207);
    else if(c.reading)c.st.normal_waves207=false;
    if(version>=35)c.io(c.st.combat_ai217);
    else if(c.reading)c.st.combat_ai217=false;
    check(!c.st.eud_fields169 || c.st.eud_fields168,"Invalid saved EUD capability combination");
    check(!c.st.eud_fields171 || (c.st.eud_fields169 && c.st.eud_fields168),"Invalid saved EUD capability combination");
    check(signature==assets_signature(ui,campaign,version)&&isCampaign==bool(campaign),"This save needs the same map and game data");
}
inline std::vector<uint8_t> save(play_ui& ui,campaign_ui* campaign,HostState& host) {
    check(eud109_valid_options(ui.st.eud95),"Invalid EUD recovery settings");
    check((campaign&&campaign->use_map_settings)||!ui.st.eud95.options109,"EUD options require Use Map Settings");
    check((ui.game_st.eud_enabled95&&ui.st.eud95.initialized)||!ui.st.eud95.recovered109,"Unexpected EUD recovery diagnostics");
    check(ui.ctf_validate105(),"Invalid flag carrier relationship");
    if(campaign) {
        campaign->eud101_validate_minimap101();
        check(campaign->eud102_validate_repulse102(),"Invalid EUD repulsion state");
        campaign->eud102_validate_presentation102();
        campaign->eud103_validate_redraw103();
        campaign->eud104_validate_pause104();
        campaign->eud105_validate_drop105();
        campaign->eud105_validate_images105();
    }
    check(!campaign||campaign->eud95_read_shadow.empty(),"Cannot save an incomplete EUD memory read");
    check(!campaign||!campaign->eud101_archive_transaction.dirty,"Cannot save an incomplete EUD archive update");
    check(!campaign||std::none_of(campaign->eud95_camera_dirty.begin(),campaign->eud95_camera_dirty.end(),[](bool dirty){return dirty;}),"Cannot save an incomplete EUD camera update");
    check(!campaign||std::none_of(campaign->eud_camera_active105.begin(),campaign->eud_camera_active105.end(),[](bool active){return active;}),"Cannot save an incomplete EUD current-origin transaction");
    std::vector<uint8_t> b;Codec c(false,b,ui.st);header(c,ui,campaign);c.io(host);c.world();c.presentation(ui,campaign);uint64_t checksum=hash(b);c.io(checksum);return b;
}
inline void verify(const std::vector<uint8_t>& bytes) {
    check(bytes.size()>=40&&bytes.size()<=MAX_BYTES,"Invalid saved game size");
    uint64_t expected=0;for(int k=0;k<8;k++)expected|=uint64_t(bytes[bytes.size()-8+k])<<(8*k);
    check(expected==hash_bytes(bytes.data(),bytes.size()-8),"Saved game is damaged");
}
inline HostState restore(play_ui& ui,campaign_ui* campaign,std::vector<uint8_t>& bytes,bool require_turn_boundary=false) {
    verify(bytes);
    auto next=std::make_unique<state>();next->global=ui.st.global;next->game=ui.st.game;
    game_player player;player.set_st(*next);auto presentation=std::make_unique<campaign_ui>(std::move(player),ui.my_player,ui.my_race);
    // Candidate validation may resolve immutable virtual graphics/text assets.
    // Reuse the archive loader, never the live mutable overlay or UI caches.
    presentation->load_data_file=ui.load_data_file;
    // Candidate palette validation needs the immutable imported baseline;
    // mutable EUD color overlays live in the candidate state, not these arrays.
    presentation->img.player_unit_colors=ui.img.player_unit_colors;
    presentation->img.player_minimap_colors=ui.img.player_minimap_colors;
    // Pre11 snapshots have no host field. Seed that newly exposed metadata
    // from this session's authoritative lobby identity, shared by every peer.
    // Schema11 overwrites it with the saved identity during candidate decode.
    presentation->rep.host_name98=ui.rep.host_name98;
    if(campaign) {
        presentation->scripts=campaign->scripts;
        presentation->use_map_settings=campaign->use_map_settings;
        presentation->network_scenario=campaign->network_scenario;
        presentation->melee_ai=campaign->melee_ai;
        presentation->melee_ai_level=campaign->melee_ai_level;
        presentation->base_defence_enabled=campaign->base_defence_enabled;
        presentation->timer_visible=campaign->timer_visible;
        presentation->scenario_boards=campaign->scenario_boards;
        presentation->scenario_objectives=campaign->scenario_objectives;
        presentation->scenario_speech_muted=campaign->scenario_speech_muted;
    }
    Codec c(true,bytes,*next);header(c,ui,campaign);HostState host;c.io(host);check(!host.bot_enabled,"This save uses the removed Zerg skirmish AI (legacy external bot); start a new skirmish");
    if(campaign&&ui.game_st.eud_enabled95) {
        // header() has resolved the live immutable asset identity. Candidate
        // overlay validation must use that same baseline, even if an EUD list
        // splice now gives a different archive priority for subsequent opens.
        // No decoded presentation cache or mutable overlay is copied here.
        presentation->eud96_graphics_raw96=campaign->eud96_graphics_assets96();
        presentation->wire_grp_loaded=true; // Candidate only validates raw bytes.
        presentation->eud96_stat_raw96=campaign->eud96_stat_assets96();
        presentation->eud96_terrain_raw96=campaign->eud96_terrain_assets96();
        presentation->eud96_vx4_extended140=campaign->eud96_vx4_extended140;
        presentation->eud96_network_raw=campaign->eud96_network_assets96();
        campaign->eud102_capture_resource102();
        presentation->eud102_resource_captured102=campaign->eud102_resource_captured102;
        presentation->eud102_resource_original102=campaign->eud102_resource_original102;
    }
    if(campaign&&ui.game_st.eud_enabled95)
        c.set_unit_layout_baseline(campaign->eud_dat_base95.captured?campaign->eud_dat_base95.units:ui.game_st.unit_types.vec);
    c.set_image_palette_baseline104(campaign&&campaign->eud_dat_base95.captured?campaign->eud_dat_base95.images:ui.game_st.image_types.vec);
    c.world();c.presentation(*presentation,campaign?presentation.get():nullptr);
    if(c.version<9) {
        // Older snapshots already contain their recorded roster. Seed the
        // new readonly EUD view from that roster, never from a discarded future.
        for(size_t player=0;player<next->eud95.player_names96.size();++player) {
            auto& row=next->eud95.player_names96[player];row.fill(0);
            const auto& name=presentation->rep.player_names[player];
            size_t length=0;while(length<24&&length<name.size()&&name[length])++length;
            if(length<name.size()&&name[length])while(length&&(uint8_t(name[length])&0xc0u)==0x80u)--length;
            std::copy_n(name.begin(),length,row.begin());
        }
    }
    check(next->eud95.first_recovery_frame195 <= next->current_frame,"Invalid saved EUD fault frame");
    check(presentation->observer159==ui.observer159,"Saved observer role differs from the game setup");
    check(c.pos==bytes.size()-8,"Unexpected saved game data");check(host.bot_slot>=-1&&host.bot_slot<8);
    check(!require_turn_boundary||next->current_frame%native_network_turn_frames97==0,"Saved multiplayer turn is incomplete");
    if(campaign&&c.version>=5)check(presentation->use_map_settings==campaign->use_map_settings&&presentation->network_scenario==campaign->network_scenario,"Saved scenario mode disagrees with its header");
    check((campaign&&presentation->use_map_settings)||!next->eud95.options109,"Saved EUD options require Use Map Settings");
    check((ui.game_st.eud_enabled95&&next->eud95.initialized)||!next->eud95.recovered109,"Unexpected saved EUD recovery diagnostics");
    if(c.version>=14)for(auto mode:next->eud_chat_mode101)
        check(!mode||(campaign&&(presentation->network_scenario?mode>=2:mode==1)),"Saved EUD chat mode disagrees with its session");
    check(presentation->ctf_validate105([&](const unit_t* u){return (c.saved_unit_layout_flags(u->unit_type)&uint32_t(unit_type_t::flag_worker))!=0;}),"Invalid saved flag carrier relationship");
    if(campaign) {
        check(!presentation->hard_campaign_ai217 || (campaign->ai_campaign_session137() &&
                !presentation->use_map_settings && !presentation->network_scenario && !presentation->spectator),
            "Saved Hard campaign AI requires a single-player campaign mission");
        presentation->eud95_validate_restore();
    }
    // DAT overlays are checked before changing live state. They are committed
    // only after the complete snapshot, including the final byte count, passed.
    if(campaign&&ui.game_st.eud_enabled95)campaign->eud95_capture_dat_base();
    // Validate raw prediction inputs without consulting future-mutated DAT.
    // Derived selection is rebuilt only after the restored overlays commit.
    check(presentation->eud109_validate_group_prediction109(),"Invalid saved control-group input");
    // No live state is touched until the entire snapshot has decoded successfully.
    ui.st=std::move(*next);auto& n=*presentation;
    ui.st.game->retail_parity222=c.use_retail_rules222;
    ui.st.game->retail_parity223=c.use_retail_rules223;
    ui.st.game->retail_parity224=c.use_retail_rules224;
    ui.st.game->retail_parity225=c.use_retail_rules225;
    ui.st.game->retail_parity226=c.use_retail_rules226;
    ui.st.game->retail_parity227=c.use_retail_rules227;
    ui.st.game->retail_parity228=c.use_retail_rules228;
    ui.st.game->retail_parity229=c.use_retail_rules229;
    ui.st.game->retail_parity230=c.use_retail_rules230;
    ui.st.game->retail_parity231=c.use_retail_rules231;
    ui.st.game->retail_parity232=c.use_retail_rules232;
    ui.st.game->retail_parity233=c.use_retail_rules233;
    ui.st.game->retail_parity234=c.use_retail_rules234;
    ui.st.game->retail_parity235=c.use_retail_rules235;
    ui.st.game->retail_parity236=c.use_retail_rules236;
    ui.st.game->retail_parity237=c.use_retail_rules237;
    ui.st.game->retail_parity238=c.use_retail_rules238;
    ui.st.game->retail_parity239=c.use_retail_rules239;
    ui.st.game->retail_parity240=c.use_retail_rules240;
    ui.st.game->retail_parity241=c.use_retail_rules241;
    ui.st.game->retail_parity242=c.use_retail_rules242;
    ui.st.game->retail_parity243=c.use_retail_rules243;
    ui.st.game->retail_parity244=c.use_retail_rules244;
    ui.st.game->retail_parity245=c.use_retail_rules245;
    ui.st.game->retail_parity246=c.use_retail_rules246;
    ui.st.game->retail_parity247=c.use_retail_rules247;
    ui.st.game->retail_parity248=c.use_retail_rules248;
    ui.st.game->retail_parity249=c.use_retail_rules249;
    ui.st.game->retail_parity251=c.use_retail_rules251;
    ui.st.game->retail_parity253=c.use_retail_rules253;
    if(campaign && campaign->presentation_mission==502)
        campaign->apply_campaign_compatibility(campaign->presentation_mission);
    if(campaign){campaign->eud95_read_shadow.clear();campaign->eud101_archive_transaction.reset();campaign->eud101_reset_palette_transaction101();campaign->eud95_camera_dirty.fill(false);campaign->eud_camera_active105.fill(false);campaign->eud_camera_dirty105.fill(false);campaign->eud96_graphics_dirty96=false;
        for(auto& cache:campaign->eud96_graphics_cache96)cache.clear(); // Restored pixels may keep identical frame headers.
        campaign->eud97_terrain_pending97=false;ui.invalidate_terrain_images97();
        if(ui.game_st.eud_enabled95){
            // The multiplayer caller projects its own player after restore.
            // Let the next canonical text tick select that final viewer;
            // discard a status message from the abandoned future meanwhile.
            campaign->eud96_status_dirty.fill(true);ui.error_text.clear();++ui.error_seq;campaign->eud96_status_seq=-1;
        }
    }
    if(campaign&&ui.game_st.eud_enabled95) {
        campaign->eud95_restore_dat();
        const_cast<game_state&>(ui.game_st).map_strings=std::move(n.eud95_restored_strings);
    }
    ui.my_player=std::move(n.my_player);
    ui.my_race=std::move(n.my_race);
    ui.spectator=std::move(n.spectator);
    ui.observer159=n.observer159;ui.observer_view159=n.observer_view159;
    ui.competitive=std::move(n.competitive);
    ui.campaign_control_lock=std::move(n.campaign_control_lock);
    ui.campaign_speech_muted=std::move(n.campaign_speech_muted);
    ui.sound_rotation=std::move(n.sound_rotation);
    ui.ack_unit=std::move(n.ack_unit);
    ui.ack_count=std::move(n.ack_count);
    ui.screen_pos=std::move(n.screen_pos);
    if(campaign) {
        // Keep pending initial capture or an uncollected local pan intact.
        // Guest multiplayer restores separately project their canonical view.
        campaign->eud95_camera_baseline_valid=n.eud95_camera_baseline_valid;
        campaign->eud95_camera_baseline_owner=n.eud95_camera_baseline_owner;
        campaign->eud95_camera_baseline_origin=n.eud95_camera_baseline_origin;
        campaign->eud95_camera_baseline_size=n.eud95_camera_baseline_size;
    }
    ui.fog_player=std::move(n.fog_player);
    ui.current_selection=std::move(n.current_selection);
    ui.current_action_state=std::move(n.current_action_state);
    ui.groups=std::move(n.groups);
    ui.outgoing=std::move(n.outgoing);
    ui.test_instant=std::move(n.test_instant);
    ui.outcome=std::move(n.outcome);
    ui.score_killed=std::move(n.score_killed);
    ui.score_razed=std::move(n.score_razed);
    ui.score_lost=std::move(n.score_lost);
    ui.score_buildings_lost=std::move(n.score_buildings_lost);
    ui.score_kills=std::move(n.score_kills);
    ui.score_razings=std::move(n.score_razings);
    // Rebuild the duplicate-death guard from the restored world. Keeping IDs
    // from the discarded future suppresses losses when those units die again.
    // This is derived state, so existing schema 1/2 saves remain compatible.
    ui.scored_losses.clear();
    for (int owner=0;owner<12;++owner) for (auto* unit:ptr(ui.st.player_units[owner]))
        if (ui.unit_dying(unit)) ui.scored_losses.insert(ui.get_unit_id(unit).raw_value);
    for (auto* unit:ptr(ui.st.dead_units)) ui.scored_losses.insert(ui.get_unit_id(unit).raw_value);
    ui.minimap_blinks223=std::move(n.minimap_blinks223);
    ui.notice_dot_until224=std::move(n.notice_dot_until224);
    ui.warned_dot225=std::move(n.warned_dot225);
    ui.tick_origin225=std::chrono::steady_clock::now();
    ui.alerts=std::move(n.alerts);
    ui.last_event_pos=std::move(n.last_event_pos);
    ui.have_last_event=std::move(n.have_last_event);
    ui.last_life=std::move(n.last_life);
    ui.last_stim=std::move(n.last_stim);
    ui.announced=std::move(n.announced);
    ui.ready_notifications=std::move(n.ready_notifications);
    ui.last_ready_sound=std::move(n.last_ready_sound);
    ui.last_ready_type=std::move(n.last_ready_type);
    ui.notice_portrait_until223={};ui.ready_portrait_type=-1;
    ui.selection_speaker223={};ui.selection_talking_until223={};
    ui.ready_queue151.clear();
    ui.events_seeded=std::move(n.events_seeded);
    ui.msg_log=std::move(n.msg_log);
    ui.player_had_units=std::move(n.player_had_units);
    ui.player_eliminated=std::move(n.player_eliminated);
    ui.regional_warning_until223=std::move(n.regional_warning_until223);
    ui.transmission_focus_until224=n.transmission_focus_until224;
    ui.alert_cooldown=std::move(n.alert_cooldown);
    ui.event_tick=std::move(n.event_tick);
    ui.restore_advisor_queue200(std::move(n.advisor_queue));
    ui.technology_notifications=std::move(n.technology_notifications);
    ui.rescue_notifications=std::move(n.rescue_notifications);
    ui.last_rescue_sound=std::move(n.last_rescue_sound);
    ui.fog_snapshots=std::move(n.fog_snapshots);
    ui.detached_fog223=std::move(n.detached_fog223);
    ui.remembered_slots223.clear();
    for (size_t index=0;index<ui.fog_snapshots.size();++index)
        if (ui.fog_snapshots[index].valid && ui.fog_snapshots[index].observed.unit_type)
            ui.remembered_slots223.insert(index);
    ui.fog_memory_viewer223=ui.fog_player;
    ui.fog_memory_frame223=ui.st.current_frame;
    ui.fog_draws223.clear();
    ui.observed_now223.clear();
    ui.rescue_flashes.clear();
    ui.fog_flashes223.clear();
    ui.clear_observed_buildings197();
#ifdef STARDROID_HD2_RUNTIME
    ui.hd2_terrain.clear_observations();
#endif
    // Renderer buffers are allocated with the isolated candidate, then moved
    // without allocation after commit. No stale pointers survive a pool rewind.
    ui.current_selection_sprites_set=std::move(n.current_selection_sprites_set);
    ui.current_selection_sprites.clear();
    ui.fog_hidden_sprite=std::move(n.fog_hidden_sprite);
    ui.cloak_shimmer_sprite=std::move(n.cloak_shimmer_sprite);
    ui.fog_frozen_sprite=std::move(n.fog_frozen_sprite);
    ui.rep=std::move(n.rep);
    ui.rep_on=std::move(n.rep_on);
    if(campaign) {
        campaign->use_map_settings=n.use_map_settings;
        campaign->network_scenario=n.network_scenario;
        campaign->eud105_reset_client_context105();
        campaign->timer_visible=n.timer_visible;
        campaign->scenario_paused_frames=n.scenario_paused_frames;
        campaign->scenario_center_active111=n.scenario_center_active111;
        campaign->scenario_center_pending111=n.scenario_center_pending111;
        campaign->scenario_center_owner111=n.scenario_center_owner111;
        campaign->scenario_center_target111=n.scenario_center_target111;
        campaign->scenario_center_accel111=n.scenario_center_accel111;
        campaign->scenario_center_phase111=n.scenario_center_phase111;
        campaign->scenario_center_node112=n.scenario_center_node112;
        campaign->scenario_center_list_owner112=n.scenario_center_list_owner112;
        campaign->scenario_center_action112=n.scenario_center_action112;
        campaign->scenario_boards=std::move(n.scenario_boards);
        campaign->scenario_objectives=std::move(n.scenario_objectives);
        campaign->scenario_speech_muted=std::move(n.scenario_speech_muted);
        campaign->units_paused=std::move(n.units_paused);
        campaign->objectives=std::move(n.objectives);
        campaign->countdown_ms=std::move(n.countdown_ms);
        campaign->timer_paused=std::move(n.timer_paused);
        campaign->deaths=std::move(n.deaths);
        campaign->scores=std::move(n.scores);
        campaign->counted_deaths=std::move(n.counted_deaths);
        campaign->switches=std::move(n.switches);
        campaign->kills=std::move(n.kills);
        campaign->events=std::move(n.events);
        campaign->towns=std::move(n.towns);
        campaign->extra_towns=std::move(n.extra_towns);
        campaign->wide_placement=n.wide_placement;
        campaign->transports_off95=n.transports_off95;
        campaign->generic_targets111=n.generic_targets111;
        campaign->last_nuke_seconds221=n.last_nuke_seconds221;
        campaign->request_policies112=n.request_policies112;
        campaign->pending_spending112=std::move(n.pending_spending112);
        campaign->readiness224=n.readiness224;
        campaign->watched_areas224=n.watched_areas224;
        campaign->detached_town_units224=std::move(n.detached_town_units224);
        campaign->region_policy112s=n.region_policy112s;
        campaign->regions112=std::move(n.regions112);
        campaign->assaults158=std::move(n.assaults158);
        campaign->supply_recovery161=n.supply_recovery161;
        campaign->supply_watches161=std::move(n.supply_watches161);
        campaign->defence_lists96=n.defence_lists96;
        campaign->defence_scripted97=n.defence_scripted97;
        campaign->panic_blocks97=n.panic_blocks97;
        campaign->resource_guards97=std::move(n.resource_guards97);
        campaign->jobs256=std::move(n.jobs256);
        campaign->reinforcements256=std::move(n.reinforcements256);
        campaign->defence_regions97=std::move(n.defence_regions97);
        campaign->threads=std::move(n.threads);
        campaign->spawned=std::move(n.spawned);
        campaign->ai_actions=std::move(n.ai_actions);
        campaign->ai_error=std::move(n.ai_error);
        campaign->ai_trace=std::move(n.ai_trace);
        // Reservations are local to one uninterrupted AI pass. A restore
        // or backward replay seek must not inherit marks from another world.
        campaign->spell_claims238.clear();
        campaign->spell_claim_frame238=-1;
        campaign->ai_clock=std::move(n.ai_clock);
        campaign->hard_campaign_ai217=n.hard_campaign_ai217;
        campaign->ai_random=std::move(n.ai_random);
        campaign->script_return223=n.script_return223;
        campaign->next_town_update223=n.next_town_update223;
        campaign->town_update_owner223=n.town_update_owner223;
        campaign->defence_alerts=std::move(n.defence_alerts);
    }
    ui.rep.map_data=ui.rep_map.data();ui.rep.map_data_size=ui.rep_map.size();ui.rep_out.clear();
    ui.iscript_unit=nullptr;ui.iscript_bullet=nullptr;ui.iscript_flingy=nullptr;ui.unit_finder_search_index=0;
    ui.current_selection_sprites.clear();std::fill(ui.current_selection_sprites_set.begin(),ui.current_selection_sprites_set.end(),nullptr);
    ui.pending_larva_morphs=std::move(n.pending_larva_morphs);
    ui.clear_pending();ui.targeting=false;ui.menu=0;ui.card.clear();
    ui.mouse_x=ui.mouse_y=-100;ui.last_recalled_group=-1;ui.flash_start=-1;ui.clamp_viewport();
    if(campaign&&c.version<20&&campaign->scenario_camera_recording111())campaign->eud95_note_camera95();
    for(auto& r:ui.st.game->regions.regions){r.pathfinder_flag=0;r.pathfinder_node=nullptr;}
    ui.eud109_rebuild_group_prediction109();
    if(campaign){campaign->eud_chat_senders203={};campaign->captions222={};}
    return host;
}
} // namespace native_save
