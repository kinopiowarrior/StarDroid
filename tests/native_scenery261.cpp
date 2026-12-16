#include "scenery261.h"

struct Case {int group,id,x,y; sprite_t* object;};
static int full_count[2],edge_count[2],missed[2],deltas[2],max_diff;
static void test(const Case& item,bool extra) {
    const auto pos=item.object->position;
    const xy cam{pos.x-W/2, std::clamp(pos.y-H/2,0,N*32-H)};
    auto& sprite=*item.object;
    const bool boundary=item.y==16||item.y==N*32-16;
    const auto original=sprite.flags;
    mask(pos,0);
    const auto sim=sync89();
    const auto* main=sprite.main_image;
    need89(main && main->grp && main->frame_index<main->grp->frames.size(), "Invalid primary image");
    const auto id=unsigned(main->image_type->id);
    if(density==2) {
        auto pack=std::atomic_load(&hd::active_pack);
        need89(pack && pack->source.at(id)>=0 && pack->get(id,main->frame_index)!=nullptr,
               "Missing remastered scenery image");
    }
    int d[2]={};
    Pixels full[2];
    for(int i=0;i<2;++i){
        auto& a=full[i];
        a=shot(i,cam);
        const bool listed=std::any_of(g_ui->sorted_sprites.begin(),g_ui->sorted_sprites.end(),
                                      [&](auto& r){return r.second==&sprite;});
        check(listed,"sprite missing from draw list backend="+std::to_string(i));
        sprite.flags|=sprite_t::flag_hidden;
        auto b=shot(i,cam);
        sprite.flags=original;
        d[i]=diff(a,b);
        if(d[i]>0)++full_count[i];
        if(extra||boundary){
            const int vis=sprite.visibility_flags;
            sprite.visibility_flags=2;
            check(!diff(shot(i,cam),b),"player mask leaked");
            sprite.visibility_flags=vis;
            check(!diff(a,shot(i,cam)),"paused frame changed");
        }
    }
    check(sim==sync89(),"simulation changed");
    check(bool(d[0])==bool(d[1]),"full coverage mismatch");
    if(!d[0] || !d[1] || extra || boundary)
        std::cout<<"FULL "<<scene<<" "<<int(sprite.main_image->image_type->id)<<" "<<d[0]<<" "<<d[1]
                 <<" gpu_delta="<<diff(full[0],full[1],1)<<" size="<<main->grp->frames[main->frame_index].size.x
                 <<"x"<<main->grp->frames[main->frame_index].size.y<<"\n";
    check(!diff(full[0],full[1],1),"full pixel mismatch");
    // In these 22 stock placements every opaque Classic GRP pixel also
    // occurs in the base megatiles. A standalone copy is still distinct.
    if(!boundary) {
        static const std::set<std::pair<int,unsigned>> duplicate{
            {1024,601},{1031,602},{1033,603},{1070,605},{1073,606},{1076,604},
            {1102,641},{1113,646},{1139,647},{1141,648},{1176,652},{1179,653},
            {1202,662},{1216,656},{1398,657},{1401,658},{1404,659},{1407,660},
            {1410,661},{1422,663},{1425,664},{1204,755}};
        check((d[0]==0)==(density==1 && duplicate.count({item.group,id})),"unexpected full coverage");
    }
    if(boundary)return;
    if(density==2)need89(g_ui->hd2_terrain.resident_bytes()>0 && g_ui->hd2_terrain.tile_count()>0,
                          "HD terrain inactive");
    for(int side=1;side<=4;++side) for(int distance=0;distance<=9;++distance){
        mask(pos,side,distance);
        const bool submitted=g_ui->sprite_drawable260(&sprite);
        // Walk the whole fringe for the reference objects. For every other
        // object test the center crossing and first excluded tile on each side.
        if(!extra && distance && submitted)continue;
        int n[2]={};
        Pixels visible[2];
        for(int i=0;i<2;++i){
            auto& a=visible[i];
            a=shot(i,cam);
            if(!g_ui->sprite_drawable260(&sprite)){
                // Submit the same artwork unconditionally. Increasing only the
                // culling rectangle leaves its actual position and fog intact.
                const auto w=sprite.width,h=sprite.height;
                sprite.width=sprite.height=1024;
                auto b=shot(i,cam);
                sprite.width=w;sprite.height=h;
                if(diff(a,b))++missed[i];
                check(!diff(a,b),"premature cull side="+std::to_string(side)+" offset="+std::to_string(distance));
            }else{
                sprite.flags|=sprite_t::flag_hidden;
                auto b=shot(i,cam);
                sprite.flags=original;
                n[i]=diff(a,b);
                if(n[i])++edge_count[i];
            }
        }
        check(bool(n[0])==bool(n[1]),"edge coverage mismatch side="+std::to_string(side)+" offset="+
                std::to_string(distance)+" pixels="+std::to_string(n[0])+"/"+std::to_string(n[1]));
        int delta=diff(visible[0],visible[1],1);
        max_diff=std::max(max_diff,delta);
        if(delta)++deltas[0];
        check(!delta, "partial pixel mismatch "+std::to_string(delta));
        ++deltas[1];
        if(!submitted)break;
    }
    if(!extra)return;
    mask(pos,5);
    for(int i=0;i<2;++i){
        const auto dark=shot(i,cam);
        sprite.flags|=sprite_t::flag_hidden;
        check(!diff(dark,shot(i,cam)),"scenery in darkness");
        sprite.flags=original;
        check(!diff(dark,Pixels(dark.size())),"nonblack unexplored pixels");
    }
    mask(pos,0,0,true);
    for(int i=0;i<2;++i){
        const auto memory=shot(i,cam);
        sprite.flags|=sprite_t::flag_hidden;
        const auto base=shot(i,cam);
        sprite.flags=original;
        check(!d[i]||diff(memory,base),"explored scenery vanished");
    }
}

// Shared world pixels must keep their fog when the screen edge moves.
// Use an empty area so no animated scenery is confused with the fog mask.
static void camera_test() {
    const xy pos{64*32,112*32};
    const xy cam{pos.x-W/2,pos.y-H/2};
    scene="camera";
    for(int shift:{0,7})for(int side=1;side<=4;++side){
        mask(pos,side,side%2?2:3);
        const xy other{cam.x+(side==1?128+shift:side==2?-96-shift:0),cam.y+(side==3?96+shift:side==4?-64-shift:0)};
        for(int i=0;i<2;++i){
            const auto a=shot(i,cam),b=shot(i,other);
            need89(g_ui->screen_pos==other,"Clamped test camera");
            const auto changing=diff(a,b,1,cam.x-other.x,cam.y-other.y);
            check(!changing,"pan side="+std::to_string(side)+" backend="+std::to_string(i)+
                " changed="+std::to_string(changing));
        }
    }
}

static void unit_test(){
    scene="hidden enemy";
    auto* u=g_campaign->trigger_create_unit(g_ui->get_unit_type(UnitTypes::Terran_Marine),{64*32,112*32},1);
    need89(u && u->sprite,"Unit control failed");
    for(int i=0;i<3;++i)native_step();
    auto* s=u->sprite;
    const xy cam{s->position.x-W/2,s->position.y-H/2};
    const auto flag=s->flags;
    for(int i=0;i<2;++i){
        mask(s->position,0);
        s->visibility_flags|=1;
        const auto observed=shot(i,cam);
        s->flags|=sprite_t::flag_hidden;
        check(diff(observed,shot(i,cam))>0,"unit control did not draw");
        s->flags=flag;
        s->visibility_flags&=~1;
        for(int side:{0,1,2,3,4}){
            mask(s->position,side,0,side==0);
            const auto hidden=shot(i,cam);
            s->flags|=sprite_t::flag_hidden;
            check(!diff(hidden,shot(i,cam)),"hidden unit leaked");
            s->flags=flag;
        }
    }
}

// Exercise every distinct CV5 megatile using the runtime's resolved tile grid.
// Keep a single camera fixed over empty map space so there are no live actors
// in the pictures. Both renderers see the same animation time and masks.
static void tile_sweep(const std::string& pack) {
    static const char* names[]={"badlands","platform","install","ashworld","jungle","desert","ice","twilight"};
    const unsigned era=g_ui->game_st.tileset_index;
    need89(era<8,"Bad terrain set");
    const auto& cv5=g_ui->global_st.tileset_cv5[era];
    need89(!cv5.empty() && cv5.size()%52==0,"Bad CV5");
    std::set<uint16_t> seen;
    for(size_t group=0;group<cv5.size();group+=52)for(size_t at=group+20;at<group+52;at+=2)
        seen.insert(uint16_t(cv5[at])|(uint16_t(cv5[at+1])<<8));
    const std::vector<uint16_t> ids(seen.begin(),seen.end());
    if(density==2) {
        hd::TerrainFile file;
        file.open(pack+"/hd2/tileset/"+names[era]+".dds.vr4",true);
        for(auto id:ids) {
            auto tile=file.decode(id);
            need89(tile.width==64 && tile.height==64,"Bad HD tile dimensions");
        }
    }
    constexpr size_t cols=W/32, rows=H/32, count=cols*rows;
    const xy cam{59*32,108*32};
    auto& tiles=g_ui->st.tiles_mega_tile_index;
    auto before=tiles;
    uint64_t signature=1469598103934665603ULL;
    int first=frames;
    int maxChannel=0, changed=0;
    for(size_t start=0;start<ids.size();start+=count) {
        for(size_t k=0;k<count;++k) {
            const size_t at=(cam.y/32+k/cols)*N+cam.x/32+k%cols;
            tiles.at(at)=ids[(start+k)%ids.size()];
        }
        for(int state=0;state<4;++state) {
            scene="tiles "+std::to_string(start)+" state="+std::to_string(state);
            const xy center{cam.x+W/2,cam.y+H/2};
            mask(center,state==3?5:state==2?1:0,0,state==1);
            const auto cpu=shot(false,cam),gpu=shot(true,cam);
            need89(g_ui->screen_pos==cam,"Tile camera moved");
            if(state==0){
                for(auto value:cpu)signature=(signature^value)*1099511628211ULL;
                need89(diff(cpu,Pixels(cpu.size()))>0,"Empty terrain page");
            }
            if(state==3){
                check(!diff(cpu,Pixels(cpu.size())) && !diff(gpu,Pixels(gpu.size())),"terrain in darkness");
            }
            int outliers=0;
            for(size_t n=0;n<cpu.size();++n)if(n%4!=3){
                const int delta=std::abs(int(cpu[n])-int(gpu[n]));
                maxChannel=std::max(maxChannel,delta);
                outliers+=delta>1;
            }
            changed+=outliers;
            check(!outliers,"CPU/GLES differing channels="+std::to_string(outliers));
        }
        for(size_t k=0;k<count;++k)
            need89(tiles.at((cam.y/32+k/cols)*N+cam.x/32+k%cols)==ids[(start+k)%ids.size()],
                   "Runtime replaced a test tile");
    }
    tiles.swap(before);
    std::cout<<"TILES "<<ids.size()<<" frames="<<frames-first<<" digest="<<signature
             <<" peak="<<maxChannel<<" channels_over_1="<<changed<<"\n";
}

int main(int argc,char** argv) {
    try {
        std::cout<<std::unitbuf;
        need89(argc==4,"Use core map-prefix pack-directory-or-dash");
        Gpu132Egl ctx;
        std::cout<<"Renderer "<<ctx.renderer()<<"\n";
        core89(argv[1]); open_archive(3,std::string(argv[2])+".scx");
        int races[8]={1,1},players[8]={1,2};
        configured_init(W,H,0,races,players,1,true,false,false,nullptr,false,false,true);
        g_ui->rep_on=false;g_ui->fog_player=0;
        for(int i=0;i<3;++i)native_step();
        if(std::string(argv[3])!="-"){
            int count=set_hd2_sprites(argv[3],true);
            need89(count>0,"No pack");
            density=2;
            std::cout<<"HD images "<<count<<"\n";
        }
        need89(g_ui->game_st.map_tile_width==N && g_ui->game_st.map_tile_height==N,"Bad map");
        std::ifstream input(std::string(argv[2])+".txt");
        Case item{};
        std::vector<Case> cases;
        while(input>>item.group>>item.id>>item.x>>item.y){
            item.object=nullptr;
            for(auto* t:ptr(g_ui->st.active_thingies))if(t->sprite && int(t->sprite->sprite_type->id)==item.id
                && t->sprite->position==xy(item.x,item.y)) item.object=t->sprite;
            if(item.object)cases.push_back(item);
            else {++errors;std::cout<<"FAIL object "<<item.id<<" missing\n";}
        }
        need89(cases.size()>2,"Empty test");
        for(size_t i=0;i<cases.size();++i) {
            const auto& r=cases[i];
            scene=std::to_string(r.group)+"/"+std::to_string(r.id)+"@"+std::to_string(r.x)+","+std::to_string(r.y);
            const bool extra=i==0||r.id==417||r.id==0;
            if(getenv("SCENERY_QUICK")&&!extra&&i+2<cases.size())continue;
            test(r,extra);
        }
        tile_sweep(argv[3]);
        camera_test();
        unit_test();
        std::cout<<"SUMMARY "<<cases.size()<<" frames="<<frames<<" full="<<full_count[0]<<"/"<<full_count[1]
                 <<" edges="<<edge_count[0]<<"/"<<edge_count[1]<<" omitted="<<missed[0]<<"/"<<missed[1]
                 <<" gpu_delta="<<deltas[0]<<"/"<<deltas[1]<<" max_pixels="<<max_diff<<" errors="<<errors<<"\n";
        close_game();set_hd2_sprites("",false);gl::release();
        return errors?2:0;
    } catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
