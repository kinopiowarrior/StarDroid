// Independently assembled uncompressed containers test decoded admission paths.
static std::vector<uint8_t> modern159(const native_replay::Parsed& p,std::vector<std::pair<std::string,std::vector<uint8_t>>> extra={}){
 std::vector<uint8_t> out;auto number=[&](uint32_t n){size_t at=out.size();out.resize(at+4);put32(out,at,n);};
 auto block=[&](const uint8_t* data,size_t size){data_loading::crc32_t crc;number(crc(data,size));number((size+8191)/8192);for(size_t at=0;at<size;at+=8192){size_t n=std::min<size_t>(8192,size-at);number(n);out.insert(out.end(),data+at,data+at+n);}};
 auto value=[&](uint32_t n){std::vector<uint8_t> b(4);put32(b,0,n);block(b.data(),b.size());};
 value(0x53526573);number(0);block(p.header.data(),p.header.size());value(p.actions.size());if(!p.actions.empty())block(p.actions.data(),p.actions.size());value(p.map.size());block(p.map.data(),p.map.size());
 std::vector<uint8_t> names(1152);block(names.data(),names.size());put32(out,16,out.size());
 if(extra.empty()){
  const uint32_t small[]={5000,2500,500,1700,100,2000,500},large[]={10000,5000,1000,3400,400,4000,1000};
  std::vector<uint8_t> limits(28);for(int i=0;i<7;i++)put32(limits,i*4,p.expanded159?large[i]:small[i]);
  std::vector<uint8_t> fixes(8),config(25);put32(fixes,0,4);put32(config,0,1);put32(config,4,10145);config[16]=5;config[18]=1;config[19]=2;config[20]=1;extra={{"LMTS",limits},{"BFIX",fixes},{"GCFG",config}};
 }
 for(auto& item:extra){out.insert(out.end(),item.first.begin(),item.first.end());auto offset=out.size();number(0);auto start=out.size();block(item.second.data(),item.second.size());put32(out,offset,out.size()-start);}
 return out;
}
static void admission159(const native_replay::Parsed& original){
 auto p=original;auto valid=modern159(p);check(native_replay::parse(valid.data(),valid.size()).actions==p.actions,"Independent modern writer differs");
 auto bad=[&](std::vector<uint8_t> bytes){rejected([&]{native_replay::parse(bytes.data(),bytes.size());},"Malformed modern replay accepted");};
 for(size_t n:{size_t(0),size_t(20),size_t(40),valid.size()-1})bad({valid.begin(),valid.begin()+n});
 auto bytes=valid;put32(bytes,4,2);bad(bytes);bytes=valid;put32(bytes,16,0);bad(bytes);
 std::vector<uint8_t> limits(28),fixes(8),config(25);const uint32_t lim[]={5000,2500,500,1700,100,2000,500};for(int i=0;i<7;i++)put32(limits,i*4,lim[i]);put32(fixes,0,4);put32(config,0,1);put32(config,4,10145);config[16]=5;config[18]=1;config[19]=2;config[20]=1;
 auto sections=std::vector<std::pair<std::string,std::vector<uint8_t>>>{{"LMTS",limits},{"BFIX",fixes},{"GCFG",config}};
 auto changed=sections;put32(changed[0].second,12,3401);bad(modern159(p,changed));changed=sections;put32(changed[1].second,4,1);bad(modern159(p,changed));changed=sections;put32(changed[2].second,0,2);bad(modern159(p,changed));
 changed=sections;put32(changed[2].second,4,9373);changed[2].second[21]=4;bad(modern159(p,changed));changed=sections;put32(changed[2].second,4,9899);changed[2].second[21]=0x22;bad(modern159(p,changed));changed=sections;put32(changed[2].second,4,0xffffffffu);bad(modern159(p,changed));changed=sections;changed[2].second[17]=1;bad(modern159(p,changed));changed=sections;changed[2].second[21]=0xff;bad(modern159(p,changed));
 changed=sections;changed.push_back(changed[0]);bad(modern159(p,changed));changed=sections;changed.erase(changed.begin());bad(modern159(p,changed));changed=sections;changed[0].first="NEW!";bad(modern159(p,changed));
 int owner=-1;for(int i=0;i<8;i++)if(p.controllers[i]==player_t::controller_occupied){owner=native_replay::u32(p.header.data()+161+i*36+4);break;}check(owner>=0,"No command owner");
 auto command=[&](std::vector<uint8_t> body){p.actions={0,0,0,0,uint8_t(body.size()+1),uint8_t(owner)};p.actions.insert(p.actions.end(),body.begin(),body.end());bad(modern159(p));};
 command({99,13});command({99,1,0,0});command({99,1,0,0,1,0});command({99,1,0,32,0,0});command({97,0,0,0,0,0,0,0,0,228,0,255,0});command({96,0,0,0,0,0,0,0,0,228,0,2});
 p=original;p.actions.clear();auto empty=modern159(p);check(native_replay::parse(empty.data(),empty.size()).actions.empty(),"Empty modern actions rejected");
 std::cout<<"PASS modern malformed containers, limits, versions and commands\n";
}
struct Command159 {uint32_t frame;uint8_t owner,op;std::vector<uint8_t> payload;};
static std::vector<Command159> commands159(const native_replay::Parsed& p){
 std::vector<Command159> result;
 for(size_t at=0;at<p.actions.size();){auto frame=native_replay::u32(p.actions.data()+at);size_t end=at+5+p.actions[at+4];at+=5;
  while(at<end){uint8_t owner=p.actions[at++],op=p.actions[at++];size_t n=0;
   switch(op){case 99:case 100:case 101:n=1+4*p.actions[at];break;case 96:n=11;break;case 97:n=12;break;case 98:n=4;break;
    case 9:case 10:case 11:n=1+2*p.actions[at];break;case 12:n=7;break;case 13:case 19:case 31:case 32:case 35:case 41:case 53:n=2;break;
    case 14:case 47:case 88:n=4;break;case 20:n=9;break;case 21:n=10;break;
    case 26:case 30:case 33:case 34:case 37:case 38:case 40:case 43:case 44:case 45:case 48:case 50:case 87:n=1;break;case 92:n=81;break;
    default:break;
   }
   check(at+n<=end,"Test command decoder crossed frame");result.push_back({frame,owner,op,{p.actions.begin()+at,p.actions.begin()+at+n}});at+=n;
  }
 }
 return result;
}
static std::vector<uint8_t> legacy_equivalent159(native_replay::Parsed p){
 check(!p.expanded159,"Classic comparison requires classic limits");auto commands=commands159(p);p.actions.clear();
 for(auto c:commands){auto& d=c.payload;
  if(c.op>=99&&c.op<=101){std::vector<uint8_t> narrow{d[0]};for(unsigned i=0;i<d[0];++i){narrow.push_back(d[1+i*4]);narrow.push_back(d[2+i*4]);}d=narrow;c.op-=90;}
  else if(c.op==96||c.op==97){d.erase(d.begin()+6,d.begin()+8);c.op-=76;}
  else if(c.op==98){d.resize(2);c.op=41;}
  for(int i=0;i<4;i++)p.actions.push_back(uint8_t(c.frame>>(i*8)));p.actions.push_back(uint8_t(d.size()+2));p.actions.push_back(c.owner);p.actions.push_back(c.op);p.actions.insert(p.actions.end(),d.begin(),d.end());
 }
 p.remastered159=false;return classic(p);
}
static void rules159(){
 auto* u=unit(UnitTypes::Terran_SCV);if(!u){for(auto* candidate:ptr(g_ui->st.visible_units)){if(!g_ui->unit_dead(candidate)){u=candidate;break;}}}check(u,"No live unit to test IDs");
 const auto generation=u->unit_id_generation;const unsigned bits=g_ui->replay_unit_tags159==1?11:13;
 unsigned field=u->index+1;if(bits==13)field=u->index==0?1:u->index<1700?u->index+1701:u->index-1698;
 for(uint32_t gen:{1u,8u,32u,512u,0x7ffffu}){u->unit_id_generation=gen;auto tag=uint32_t(field)|(gen<<bits);check(g_ui->replay_tag159(tag)==u,"Wide tag generation was truncated");check(!g_ui->replay_tag159(uint32_t(field)|((gen-1)<<bits)),"Stale wide tag resolved");}u->unit_id_generation=generation;
 auto& rules=const_cast<game_state&>(g_ui->game_st);const bool scv=rules.remastered_scv159;const int orders=g_ui->st.active_orders_size,count=u->order_queue_count;const auto* current=u->order_type;
 const auto* move=g_ui->get_order_type(Orders::Move);const auto* collision=g_ui->get_order_type(Orders::ResetCollision);
 auto threshold=g_ui->st.orders_container.allocation_limit*9/10;u->order_type=move;u->order_queue_count=7;g_ui->st.active_orders_size=threshold-1;check(g_ui->can_allocate_replay_order159(u,move),"Order capacity below threshold rejected");g_ui->st.active_orders_size=threshold;check(!g_ui->can_allocate_replay_order159(u,move),"Order capacity threshold ignored");
 u->order_type=g_ui->get_order_type(Orders::ResetHarvestCollision);check(g_ui->can_allocate_replay_order159(u,move),"Harvest collision exception lost");u->order_type=g_ui->get_order_type(Orders::ConstructingBuilding);u->order_queue_count=8;rules.remastered_scv159=false;check(!g_ui->can_allocate_replay_order159(u,collision),"Old build gained SCV behavior");rules.remastered_scv159=true;check(g_ui->can_allocate_replay_order159(u,collision),"New build lost SCV behavior");check(!g_ui->can_allocate_replay_order159(u,move),"SCV exception applied to wrong order");
 rules.remastered_scv159=scv;u->order_type=current;u->order_queue_count=count;g_ui->st.active_orders_size=orders;
}
