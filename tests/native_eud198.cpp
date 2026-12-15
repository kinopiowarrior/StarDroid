// Build with tests/run_eud198.py and original Classic game MPQs.
#define main integration89_main
#include "native_ums_integration89.cpp"
#undef main
#include <fstream>
using U198=UnitTypes;
using O198=Orders;
static unsigned failures198=0;
template<typename Check> static void check198(unsigned item,const char* name,Check check) {
    bool pass=false;
    try { pass=check(); } catch (const std::exception& e) { std::cerr<<name<<": "<<e.what()<<"\n"; }
    std::cout<<(pass?"PASS ":"FAIL ")<<item<<" "<<name<<std::endl;
    if(!pass) ++failures198;
}
static void eud_map198(const std::string& map) {
    map89(map);
    need89(g_ui->game_st.eud_enabled95,"authored UMS did not enable its EUD interpreter");
    g_campaign->eud95_initialize();
}
static void local198(const std::string& map) {
    eud_map198(map);
    auto& ui=*g_campaign; auto& st=ui.st;
    uint8_t key[]={206,65,1},camera[]={207,0x20,1,0xa0,1},mouse[]={213,0,123,0,111,0};
    auto cmd=[&](uint8_t *p,size_t n){return ui.read_action(0,p,n);};
    check198(62,"encoded per-player key, pointer and camera commands", [&]{
        return cmd(key,sizeof key)&&cmd(mouse,sizeof mouse)&&cmd(camera,sizeof camera)&&
          ui.eud95_read(0x596a58)==0x100 && ui.eud95_read(0x6cddc4)==123 && ui.eud95_read(0x6cddc8)==111 &&
          ui.eud95_read(0x628448)==288 && ui.eud95_read(0x628470)==416;});
    check198(62,"screen tile words follow the ordered camera", [&]{
        return ui.eud95_read(0x57f1d0)==(9u|13u<<16) && ui.eud95_read(0x628498)==9 && ui.eud95_read(0x6284ac)==13;});
    check198(62,"renderer-only pan leaves trigger-visible input unchanged", [&]{
        auto pos=st.eud_cameras95[0];g_ui->screen_pos={400,400};
        return ui.eud95_read(0x628448)==uint32_t(pos.x)&&ui.eud95_read(0x6cddc4)==123;});
    check198(62,"input survives save and is cleared by the ordered release", [&]{
        auto saved=save_game();ui.st.eud_pointer105[0]={};restore_game(saved);
        uint8_t release[]={209};bool accepted=cmd(release,sizeof release);
        return ui.eud95_read(0x6cddc4)==123 && accepted && !ui.eud95_read(0x596a58) && !ui.eud95_read(0x6cddc0);});
}
static void recording198(const std::string& map) {
    std::vector<uint64_t> firstView;
    for(int local=0;local<2;++local) {
        close_game();open_archive(3,map);
        int races[8]={1,1,1,1,1,1,1,1},controllers[8]={1,1,0,0,0,0,0,0};
        configured_init(640,480,local,races,controllers,0,true,false,true,nullptr,false,false,true,nullptr,nullptr,0,2,24);
        std::vector<uint64_t> hashes;
        for(int frame=0;frame<48;frame+=4) {
            std::array<std::vector<uint8_t>,8> turn{};
            for(int owner=0;owner<2;++owner) {
                a_vector<uint8_t> bytes;bw_cmd cmd(bytes);
                cmd.eud_key95(64+owner,frame<24);cmd.eud_camera95({32+frame*2,64+owner*32});
                cmd.eud_pointer105(frame==0?1:frame==24?2:0,{100+owner*140+frame,110});
                turn[owner].assign(bytes.begin(),bytes.end());
            }
            net_apply_all(turn);
            for(int i=0;i<4;++i){net_step();hashes.push_back(sync89());}
        }
        const auto recorded=native_replay::save();
        const auto parsed=native_replay::parse(recorded.data(),recorded.size());
        const auto world=world_bytes89();native_replay::open(recorded.data(),recorded.size());
        bool exact=parsed.frames==48;
        for(int i=0;i<48;++i){native_step();exact&=sync89()==hashes[i];}
        check198(62,local?"second player's recording replays every input frame":"first player's recording replays every input frame",
            [&]{return exact && world_bytes89()==world;});
        if(local)check198(62,"different local viewpoints produce identical ordered input hashes",[&]{return hashes==firstView;});
        else firstView=hashes;
    }
}
static void context198(const std::string& map) {
    eud_map198(map);auto& c=*g_campaign;auto& st=c.st;
    check198(63,"current-player DWORD supports masked byte replacement", [&]{
        c.eud95_write(0x6509b0,6);c.eud95_write(0x6509b0,0x100,0xff00);
        bool ok=st.eud95.cp==0x106&&c.eud95_read(0x6509b0)==0x106;c.eud95_write(0x6509b0,0);return ok;});
    check198(63,"EUD frame write advances and masked rewrite changes the running clock", [&]{
        c.eud95_write(0x57f23c,5000);if(st.current_frame!=5000)return false;
        c.eud95_write(0x57f23c,0,0xff00);g_ui->state_functions::next_frame();
        return st.current_frame==137 && c.eud95_read(0x57f23c)==137;});
    check198(63,"frame jump skips past replay input and consumes the next due record", [&]{
        action_state ast; action_functions f(st,ast);st.current_frame=5;
        ast.player_id[0]=0;ast.next_action_frame=3;
        uint8_t data[]={3,0,0,0,4,0,206,66,1,5,0,0,0,4,0,206,67,1,7,0,0,0,4,0,206,68,1};
        f.execute_actions(data,data+sizeof(data));
        return !st.eud_keys95[0][66] && st.eud_keys95[0][67] && !st.eud_keys95[0][68] && ast.next_action_frame==7;});
    check198(63,"expansion byte retains nonboolean values and gates live upgrades and tech", [&]{
        auto up=UpgradeTypes(50);auto tech=TechTypes(24);st.upgrade_levels[0][up]=2;st.tech_researched[0][tech]=true;
        c.eud95_write(0x58f440,0);bool off=!c.player_upgrade_level(0,up)&&!c.player_has_researched(0,tech);
        c.eud95_write(0x58f440,5,255);return off && c.eud95_read(0x58f440)==5 && c.player_upgrade_level(0,up)==2 && c.player_has_researched(0,tech);});
    check198(63,"start location changes normal AI script entry and survives save", [&]{
        const uint32_t addr=0x58d720+4,point=320u|(352u<<16);
        c.eud95_write(addr,point);auto saved=save_game();c.eud95_write(addr,48u|(48u<<16));restore_game(saved);
        auto& blob=c.scripts[0];blob.assign(41,0);blob[0]=9;blob[4]=36;
        const uint32_t id=0x38393141;for(int j=0;j<4;++j)blob[9+j]=id>>(j*8);blob[13]=4;
        c.threads.clear();c.ai_start(1,id,0);
        return c.eud95_read(addr)==point&&c.threads.size()==1&&c.threads[0].pos==xy(320,352);});
    check198(63,"pause allowance write reaches ordered shared pause handling", [&]{
        c.eud95_write(0x58d718,9,255);c.network_scenario=true;c.on_game_pause104(0,true);
        bool ok=st.eud95.game_paused104&&st.eud95.pause_remaining104[0]==8;c.on_game_pause104(0,false);c.network_scenario=false;return ok;});
    check198(63,"197 frame read-modify-restore keeps its original clock", [&]{
        st.updated_rules198=false;auto before=st.current_frame;c.eud95_write(0x57f23c,700);
        bool old=(st.current_frame==before);c.eud95_write(0x57f23c,uint32_t(before));st.updated_rules198=true;return old;});
}
static void units198(const std::string& map) {
    eud_map198(map);auto& c=*g_campaign;auto& st=c.st;
    auto* probe=c.create_completed_unit(c.get_unit_type(U198::Protoss_Probe),{320,352},0);
    need89(probe&&probe->sprite,"probe creation failed");auto ua=c.eud95_unit_pointer(probe),sa=c.eud95_sprite_pointer(probe->sprite);
    check198(70,"live shield regeneration after DWORD and low-byte writes", [&]{
        c.eud95_write(ua+0x60,0);c.update_unit_values(probe);bool first=probe->shield_points.raw_value==7&&c.eud95_read(ua+0x60)==7;
        c.eud95_write(ua+0x60,20,255);c.update_unit_values(probe);return first&&c.eud95_read(ua+0x60)==27;});
    check198(70,"CUnit sprite pointer resolves to live owner and position", [&]{return c.eud95_read(ua+12)==sa&&
        (c.eud95_read(sa+8)>>16&255)==unsigned(probe->owner)&&c.eud95_read(sa+20)==(320u|(352u<<16));});
    check198(70,"valid sprite identity updates the live record and preserves unit ownership", [&]{
        c.eud95_write(sa+8,0x020500e3);return uint32_t(probe->sprite->sprite_type->id)==0xe3&&probe->sprite->owner==5&&
            c.eud95_read(sa+8)==0x020500e3&&probe->owner==0;});
    check198(70,"invalid sprite identity stays virtual until a valid write replaces it", [&]{
        c.eud95_write(sa+8,0x010c0100);bool unchanged=uint32_t(probe->sprite->sprite_type->id)==0xe3&&probe->sprite->owner==5&&
            c.eud95_read(sa+8)==0x010c0100;c.eud95_write(sa+8,0x00030010);
        return unchanged&&uint32_t(probe->sprite->sprite_type->id)==16&&probe->sprite->owner==3&&c.eud95_read(sa+8)==0x00030010;});
    check198(70,"sprite position follows its new tile list and dimension writes clear its fields", [&]{
        c.eud95_write(sa+20,480u|(494u<<16));c.eud95_write(sa+16,0x12345678);
        const auto& line=st.sprites_on_tile_line[494/32];size_t count=0;for(const auto& s:line)if(&s==probe->sprite)++count;
        return count==1&&probe->sprite->position==xy(480,494)&&c.eud95_read(sa+16)==0&&probe->sprite->width==0&&probe->sprite->height==0;});
    check198(70,"inactive sprite storage and live virtual identities survive save and restore", [&]{
        const auto free=c.eud95_read(0x63fe30);c.eud95_write(free+20,0x00400020);
        auto saved=save_game();c.eud95_write(free+20,0);restore_game(saved);
        return c.eud95_read(free+20)==0x00400020&&c.eud95_read(sa+8)==0x00030010;});
    check198(71,"order free head uses the recorded classic table and returns live next links", [&]{
        auto addr=c.eud95_read(0x64b2e0);return addr>=0x6416a0 && addr<0x64b2e0 && (addr-0x6416a0)%20==0 &&
             c.eud95_read(addr+4)>=0x6416a0 && c.eud95_read(addr+4)<0x64b2e0;});
    check198(71,"197 free order table preserves its original virtual range", [&]{
        st.updated_rules198=false;auto addr=c.eud95_read(0x64b2e0);st.updated_rules198=true;return addr>=0x38000000 && addr<0x38000000+40000;});
}
static void chain198(const std::string& map) {
    eud_map198(map);auto& c=*g_campaign;auto& e=c.st.eud95;
    const auto count=e.strings.size();need89(count>=128,"map string backing missing");
    const uint32_t head=0x191943c8u+uint32_t((count-100)&~3u),node2=head+16,node3=head+32;
    const auto spriteRoot=0x63fe30u,orderRoot=0x64b2e0u;
    auto& sprites=c.st.sprites_container;auto& orders=c.st.orders_container;
    const auto capacity=orders.allocation_limit,spriteCapacity=sprites.allocation_limit;
    check198(71,"cyclic map-string chain fails before any pool changes", [&]{
        c.eud95_write(head+4,head);c.eud95_write(spriteRoot,head);bool rejected=false;
        try {c.eud95_finish_pool_writes();} catch(const std::exception&){rejected=true;}
        return rejected && sprites.allocation_limit==spriteCapacity && !e.pools[1].count && !e.pools[1].pending_head;});
    c.eud95_write(head+4,node2);c.eud95_write(node2+4,node3);c.eud95_write(node3+4,0);
    c.eud95_write(spriteRoot,head);c.eud95_finish_pool_writes();
    const auto segment=eud95_pool_layout95(1).legacy_size;
    check198(71,"three STR next-links commit four fresh sprites in native insertion order", [&]{
        std::vector<size_t> order;for(auto& item:sprites.free_list)order.push_back(item.index);
        return e.pools[1].count==4 && order==std::vector<size_t>{segment,segment+3,segment+2,segment+1} &&
            c.eud95_read(spriteRoot)==head && c.eud95_read(c.eud95_read(head+4))==head && orders.allocation_limit==capacity;});
    check198(71,"out-of-region head cannot change an installed small pool", [&]{
        c.eud95_write(spriteRoot,0x500000);c.eud95_finish_pool_writes();return e.pools[1].count==4;});
    check198(71,"zero order head yields one genuine allocatable order and keeps stock active objects", [&]{
        auto* prior=c.create_order(c.get_order_type(O198::Stop),order_target_t{});if(!prior)return false;
        c.eud95_write(orderRoot,0);
        if(c.eud95_read(orderRoot)!=0 || orders.allocation_limit!=capacity || e.pools[3].count)return false;
        c.eud95_finish_pool_writes();
        auto* fresh=c.create_order(c.get_order_type(O198::Stop),order_target_t{});
        bool ok=e.pools[3].count==1&&fresh&&fresh!=prior&&fresh->index==eud95_pool_layout95(3).legacy_size &&
            orders.try_get(prior->index)==prior && orders.free_list.empty();
        if(fresh)orders.push(fresh);orders.push(prior);return ok;});
    check198(71,"small pool descriptor and usable sprite head resume from save", [&]{
        auto saved=save_game();restore_game(saved);auto* sprite=c.create_sprite(c.get_sprite_type(SpriteTypes(16)),{480,480},0);
        bool ok=sprite && sprite->index==segment && c.eud95_read(spriteRoot)!=head && c.st.eud95.pools[3].count==1;
        if(sprite)c.destroy_sprite(sprite);return ok;});
}
static void buttons198(const std::string& map) {
    eud_map198(map);auto& c=*g_campaign;auto& st=c.st;
    check198(68,"stock button table rebuild, bounded action mapping, and restore", [&]{
        const uint32_t set=0x5187e8+19*12, original=c.eud95_read(set+4);
        c.eud95_write(set+4,0x517c10);c.eud95_validate_buttons95(st.eud95);
        const bool changed=st.eud95.button_words.count(set+4) && c.eud95_read(set)==6 && c.eud95_read(set+8)==2;
        auto bad=st.eud95;bad.button_words[set+4]=0x100000;
        auto span=c.eud98_button_span_for98(bad,19);
        bool rejected=!c.eud95_button_blob95(bad,span.pointer,20);
        c.eud95_write(set+4,original);return changed&&rejected&&!st.eud95.button_words.count(set+4);});
    auto* worker=c.create_completed_unit(c.get_unit_type(U198::Terran_SCV),{512,512},0);
    auto* depot=c.get_unit_type(U198::Terran_Supply_Depot);auto* order=c.get_order_type(O198::PlaceProtossBuilding);
    st.current_minerals[0]=5000;
    auto program=c.eud95_requirement_program(st.eud95,4,unsigned(order->id));
    auto at=std::find_if(program.ops.begin(),program.ops.end(),[](const auto& op){return op.code==0xff02 && op.arg==unsigned(U198::Protoss_Probe);});
    check198(68,"installed Probe requirement rejects an SCV before the map edit", [&]{
        return at!=program.ops.end() && !c.unit_build_order_valid(worker,order,depot,0);});
    check198(68,"edited Probe requirement lets an SCV warp in a Terran Supply Depot", [&]{
        if(at==program.ops.end())return false;uint32_t address=at->address+2,shift=(address&2)*8;
        c.eud95_write(address&~3u,unsigned(U198::Terran_SCV)<<shift,65535u<<shift);
        action_state a;action_functions commands(st,a);a.selection[0].push_back(worker);
        xy_t<size_t> tile{19,17};
        if(!commands.action_build(0,order,depot,tile))return false;
        bool warping=false;
        for(int i=0;i<2400;++i){
            c.state_functions::next_frame();
            for(auto* u:ptr(st.player_units[0]))if(u->unit_type==depot) {
                warping|=u->order_type->id==O198::IncompleteWarping;
                if(warping && c.u_completed(u))return true;
            }
        }
        return false;});
    auto writeHalf=[&](uint32_t base,unsigned index,uint16_t value) {
        const uint32_t where=base+index*2u,shift=(where&2u)*8u;
        c.eud95_write(where&~3u,uint32_t(value)<<shift,65535u<<shift);
    };
    check198(68,"Engineering Bay applies an EUD zero-time Infantry Weapons upgrade", [&]{
        auto* bay=c.create_completed_unit(c.get_unit_type(U198::Terran_Engineering_Bay),{810,900},0);
        auto* upgrade=c.get_upgrade_type(UpgradeTypes::Terran_Infantry_Weapons);
        // This UMS starts the player at Infantry Weapons level two. The third
        // level requires a completed Science Facility in addition to the Bay.
        auto* lab=c.create_completed_unit(c.get_unit_type(U198::Terran_Science_Facility),{1200,900},0);
        if(!bay||!lab)return false;
        c.u_set_status_flag(bay,unit_t::status_flag_grounded_building);
        st.current_minerals[0]=st.current_gas[0]=5000;
        writeHalf(0x655b80u,unsigned(upgrade->id),0);writeHalf(0x655940u,unsigned(upgrade->id),0);
        action_state a;action_functions commands(st,a);a.selection[0].push_back(bay);
        auto initial=c.player_upgrade_level(0,upgrade->id);
        if(!commands.action_upgrade(0,upgrade))return false;
        for(int i=0;i<12;++i)c.state_functions::next_frame();
        return c.player_upgrade_level(0,upgrade->id)==initial+1;});
    check198(68,"Command Center trains an SCV using the map's edited build time", [&]{
        auto* center=c.create_completed_unit(c.get_unit_type(U198::Terran_Command_Center),{1000,1140},0);
        auto* scv=c.get_unit_type(U198::Terran_SCV);if(!center)return false;
        writeHalf(0x660428u,unsigned(scv->id),60);st.current_minerals[0]=5000;
        const int workers=c.st.completed_unit_counts[0][scv->id];
        action_state a;action_functions commands(st,a);a.selection[0].push_back(center);
        if(!commands.action_train(0,scv))return false;
        for(int i=1;i<=76;++i){c.state_functions::next_frame();if(c.st.completed_unit_counts[0][scv->id]>workers)return i>=60;}
        return false;});
    check198(68,"197 cross-race warp retains its old missing-animation signal", [&]{
        auto* specimen=c.create_unit(depot,{850,750},0);if(!specimen)return false;
        c.set_unit_order(specimen,c.get_order_type(O198::IncompleteWarping));
        st.updated_rules198=false;specimen->order_state=2;specimen->order_signal=1;
        c.order_IncompleteWarping(specimen);bool stalled=specimen->order_state==3 && !(specimen->order_signal&1);
        c.order_IncompleteWarping(specimen);st.updated_rules198=true;
        return stalled&&!c.u_completed(specimen);});
}
static void archive198(const std::string& map) {
    eud_map198(map);auto& c=*g_campaign;const auto& blob=c.game_st.eud_archive95;const auto view=eud_archive95::validate(blob);
    auto actual=[&](uint32_t base,const uint8_t* bytes,size_t length) {for(size_t i=0;i<length;i+=4)
        if(c.eud95_read(base+uint32_t(i))!=c.eud95_le(bytes+i))return false;return true;};
    check198(72,"recorded Storm sentinel, import and complete live archive chain", [&]{
        auto head=0x1505adf8u,first=c.eud95_read(head+8),last=c.eud95_read(head+4);
        auto at=first;unsigned n=0;uint32_t prev=head+4;
        for(;at!=~(head+4)&&n<5;++n){if(c.eud95_read(at)!=prev)return false;prev=at;at=c.eud95_read(at+4);}
        return c.eud95_read(0x4fe544)==0x15021a00&&last==prev&&n==4;});
    check198(72,"map handle offsets expose all original MPQ header, block and hash DWORDs", [&]{
        auto h=c.eud95_read(0x1505adfc);auto header=c.eud95_read(h+0x130),blocks=c.eud95_read(h+0x134),hash=c.eud95_read(h+0x138);
        return c.eud95_read(header)==0x1a51504d && actual(header,view.header,32)&&actual(blocks,view.blocks,view.block_bytes)&&actual(hash,view.hashes,view.hash_bytes);});
    check198(72,"relocated sector size and archive offset match the original map metadata", [&]{
        auto h=c.eud95_read(0x1505adfc);
        return c.eud95_read(h+0x120)==(512u<<view.header[14]) && c.eud95_read(h+0x12c)==c.eud95_le(blob.data()+24);});
    check198(72,"immutable MPQ header bytes match the actual map file", [&]{
        std::ifstream stream(map,std::ios::binary);std::array<uint8_t,32> bytes{};
        stream.read((char*)bytes.data(),bytes.size());return stream.good()&&std::equal(bytes.begin(),bytes.end(),view.header);});
}
int main(int argc,char** argv) {
    try {need89((argc==3||argc==4),"Expected CORE, authored UMS fixture and optional two-player EUD map");core89(argv[1]);
        local198(argv[2]);if(argc==4)recording198(argv[3]);context198(argv[2]);units198(argv[2]);chain198(argv[2]);buttons198(argv[2]);archive198(argv[2]);close_game();
        return failures198?1:0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}
