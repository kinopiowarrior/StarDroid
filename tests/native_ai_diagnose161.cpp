// Read-only natural-state examination; optional release mode then performs an
// explicitly reported one-time unpaid-supply cancellation causality experiment.
#define main original_integration89_main
#include "native_ums_integration89.cpp"
#undef main
int main(int n,char**v){try{need89(n==8||n==9,"CORE MAP RACE0 RACE1 EXPANSION DIFFICULTY SAVE [release]");core89(v[1]);close_game();open_archive(3,v[2]);int races[8]={atoi(v[3]),atoi(v[4])},controllers[8]={2,2};configured_init(640,480,0,races,controllers,atoi(v[6]),atoi(v[5]),false,false,nullptr,false,false,false,nullptr,nullptr,0,0,24,0,0,true);
 std::ifstream f(v[7],std::ios::binary);std::vector<uint8_t>b((std::istreambuf_iterator<char>(f)),{});restore_game(b);auto before=sync89();auto&a=*g_campaign;
 for(int p=0;p<2;++p){int race=int(a.st.players[p].race);auto&policy=a.region_policy112s[p];
 std::cout<<"PLAYER owner="<<p<<" frame="<<a.st.current_frame<<" supplyUsed="<<a.st.supply_used[p][race].integer_part()<<" supplyAvailable="<<a.st.supply_available[p][race].integer_part()<<" supplyMax="<<a.max_supply95(p,race).integer_part()<<" budget="<<int(policy.repeat_attacks)<<" targetExpansion="<<policy.target_expansion<<" phase="<<policy.attack_phase<<" pending=";
 for(auto&r:a.pending_spending112[p])std::cout<<r.type<<",";std::cout<<"\n";
 for(int kind:{12,71,72}){auto*type=a.get_unit_type(UnitTypes(kind));std::cout<<"WANTED owner="<<p<<" type="<<kind<<" count="<<a.ai_owned_count112(p,kind)<<" limit="<<a.towns[p].limits[kind]<<" allowed="<<a.game_st.unit_type_allowed[p][type->id]<<" supply="<<a.has_available_supply_for(p,type,false)<<" resources="<<a.has_available_resources_for(p,type)<<" producers=";
 for(auto*u:ptr(a.st.player_units[p]))if(!a.unit_dying(u)&&a.unit_can_build(u,type))std::cout<<int(u->unit_type->id)<<":"<<u->build_queue.size()<<":"<<a.unit_is_disabled(u)<<",";std::cout<<"\n";}
 }
 for(int p=0;p<2;++p)for(auto*u:ptr(a.st.player_units[p]))if(!a.unit_dying(u)&&a.ut_worker(u)&&!u->build_queue.empty()&&a.ut_building(u->build_queue.front())){
 auto*type=u->build_queue.front();std::cout<<"BUILDER owner="<<p<<" id="<<a.get_unit_id(u).raw_value<<" type="<<int(type->id)<<" pos="<<u->position.x<<","<<u->position.y<<" target="<<u->order_target.pos.x<<","<<u->order_target.pos.y<<" canPlace="<<a.can_place_building(u,p,type,u->order_target.pos,false,false)<<" atMove="<<a.unit_is_at_move_target(u)<<" immovable="<<a.u_immovable(u)<<" moveState="<<u->movement_state<<" counter="<<u->pathing_collision_counter;
 if(u->path){auto*c=a.get_unit(u->path->last_collision_unit);std::cout<<" pathAge="<<a.st.current_frame-u->path->creation_frame<<" source="<<u->path->source.x<<","<<u->path->source.y<<" destination="<<u->path->destination.x<<","<<u->path->destination.y<<" delay="<<u->path->delay<<" pathFlags="<<u->path->state_flags<<" collision="<<(c?int(c->unit_type->id):-1);}else std::cout<<" path=null";std::cout<<"\n";
 }
 int neutral=0;for(auto*u:ptr(a.st.player_units[11]))if(!a.unit_dying(u)&&!a.ut_resource(u)){++neutral;std::cout<<"NEUTRAL type="<<int(u->unit_type->id)<<" pos="<<u->position.x<<","<<u->position.y<<" hp="<<u->hp.integer_part()<<" invincible="<<a.u_invincible(u)<<"\n";}
 need89(sync89()==before,"Read-only diagnostic mutated synchronized state");
 if(n==9){need89(std::string(v[8])=="release","Unknown diagnostic intervention");int released=0;
 for(auto*u:ptr(a.st.player_units[0]))if(a.ut_worker(u)&&!a.unit_dying(u)&&!u->current_build_unit&&!u->build_queue.empty()&&(u->build_queue.front()->id==UnitTypes::Terran_Supply_Depot||u->build_queue.front()->id==UnitTypes::Protoss_Pylon)){a.cancel_build_queue(u);a.issue_order(u,false,a.get_order_type(Orders::Stop),{});++released;}
 std::cout<<"INTERVENTION releasedUnpaidSupply="<<released<<" noResourceOrHealthChanges=true\n";
 for(int f=1;f<=12000&&!g_ui->outcome;++f){native_step();if(f%24==0)g_ui->poll_events();if(f%600==0){int race=int(a.st.players[0].race);std::cout<<"RECOVERY frame="<<a.st.current_frame<<" supply="<<a.st.supply_used[0][race].integer_part()<<"/"<<a.st.supply_available[0][race].integer_part()<<" bc="<<a.ai_owned_count112(0,12)<<" arbiter="<<a.ai_owned_count112(0,71)<<" attacks="<<a.towns[0].attacks<<"\n";}}
 }
std::cout<<"PASS "<<(n==9?"one-time supply intervention":"read-only state diagnostic")<<" neutral="<<neutral<<" observedHash="<<before<<"\n";close_game();return 0;}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
