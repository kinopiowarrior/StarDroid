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
int main(int argc,char** argv)try{
    std::string p=argv[1];open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
    for(int i:{228,106,107,109,110,111,112,113,114,115,116,117,118,120,122,123,124,125,130,131,132,133,134,135,136,137,138,139,140,141,142,143,144,146,149,154,155,156,157,159,160,162,163,164,165,166,167,169,170,171,172,176,177,178,188}){
    setup();
    auto& g=*g_campaign;g.st.alliances[0][1]=0;g.st.alliances[1][0]=0;
    for(int i=0;i<44;++i){g.st.tech_researched[0][TechTypes(i)]=true;g.st.game->tech_available[0][TechTypes(i)]=true;}
    unit_t* actors[228]={};
    for(int i:{0,1,2,7,9,11,12,34,41,45,46,63,64,67,69,71,60})actors[i]=make(U(i),0,{450,540});
    for(int n:{11,69}){auto* u=make(U::Terran_Marine,0,{520,570});g.unit_load_target(actors[n],u);}
    g.fog_player=0;

        unit_t* tile=i==228?nullptr:make(U(i),i==176||i==188?11:1,{1360,1160});
        for(auto& t:g.st.tiles){t.explored&=~1;t.visible|=1;}
        auto pos=tile?tile->position:xy(960,880);g.screen_pos=pos-xy(320,190);
        if(tile){tile->sprite->visibility_flags=1;g.snapshot_fog_sprite(tile->sprite,tile);tile->sprite->visibility_flags=0;}
        U seen=U::None;if(tile&&(!g.flash_remembered_at223(pos,&seen)||int(seen)!=i))continue;
        auto click=[&](int a,int o,play_ui::targ_t mode,bool single=false,int variant=0){
            auto* actor=actors[a];actor->energy=fp8::integer(200);choose({actor});g.error_text.clear();
            g.pending_spell_order=Orders(o);g.pending_spell_unit=single;g.start_target(mode);
            g.issue_target(pos);
            auto pkt=last_packet();int actual=pkt.empty()?-1:pkt[0]==204?pkt[11]:pkt[0]==21?pkt[9]:pkt[0]+300;
            int err=-1;if(!g.error_text.empty())for(int j=840;j<1500;++j)if(g.error_text==g.stat_name(j)){err=j+1;break;}
            if(err==876&&(o==145||o==120)){
                int e=g.cursor_error226(actor,pos,nullptr,U(i));
                if(e>0 && g.error_text==g.stat_name(e-1))err=e;
            }
            printf("t %d %d %d %d %d 0 0 0 200 %d %d %d %d 0\n",variant?variant:7,a,o,mode,i,actual,err,int(pkt.size()),int(actor->status_flags));
            printf("f actor=%d order=%d seen=%d result=%d remembered=%d error=%s\n",a,o,i,actual,pkt.size()>=10?int(pkt[7]):-1,g.error_text.c_str());
        };
        click(7,34,g.T_REPAIR);click(7,79,g.T_GATHER);click(41,79,g.T_GATHER);click(64,79,g.T_GATHER);click(0,8,g.T_ATTACK);click(0,152,g.T_PATROL);click(11,94,g.T_LOAD);click(11,112,g.T_UNLOAD);click(69,94,g.T_LOAD);click(69,112,g.T_UNLOAD);
        for(int j=0;j<44;++j)if(auto* s=g.find_spell(TechTypes(j)))if(actors[int(s->caster)]&&s->order!=Orders::PlaceMine)
            click(int(s->caster),int(s->order),g.T_SPELL,s->targ_unit);
        if(i==228){
            auto& t=g.st.tiles[g.tile_index(pos)];auto prev=t.flags;
            for(int k:{8,9,10}){
                t.flags=(t.flags&~(tile_t::flag_has_creep|tile_t::flag_walkable))|(k==8?0:k==9?tile_t::flag_walkable:tile_t::flag_has_creep);
                click(2,132,g.T_SPELL,false,k);
            }
            t.flags=prev;
        }
    }
    close_game();return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
