// Actual natural160 supply deadlocks, plus bounded eligibility/persistence checks.
#pragma once
static std::vector<uint8_t> supply_read161(const std::string& path){std::ifstream f(path,std::ios::binary);need89(bool(f),"Missing natural supply snapshot");return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)),{});}
static void supply_guards161(std::vector<uint8_t>& saved) {
 restore_game(saved);auto&a=*g_campaign;need89(!a.supply_watches161[0].empty(),"No in-progress supply watch");
 const auto sample=a.supply_watches161[0].front();
 auto reset=[&](){restore_game(saved);auto*worker=a.get_unit(sample.worker);need89(worker&&a.ai_supply_builder161(0,worker),"Natural supply builder disappeared");return worker;};
 for(int mode=0;mode<5;++mode){auto*w=reset();a.supply_watches161={};if(mode==0)a.melee_ai=false;if(mode==1)a.melee_ai_level=2;if(mode==2)a.st.players[0].controller=player_t::controller_occupied;if(mode==3)a.supply_recovery161=false;if(mode==4){a.use_map_settings=true;a.melee_ai=false;}
  auto before=sync89();auto world=world_bytes89();a.ai_recover_supply161(0);need89(sync89()==before&&world_bytes89()==world,"Recovery escaped Original computer/profile guard");
  a.melee_ai=true;a.melee_ai_level=3;a.supply_recovery161=true;a.use_map_settings=false;}
 auto progress=[&](int kind){auto*w=reset();auto&watch=a.supply_watches161[0].front();a.ai_clock=watch.last_progress+480;
  if(kind==0)watch.position.x+=32;if(kind==1)watch.target.x+=32;if(kind==2)watch.type=watch.type==109?156:109;
  a.ai_recover_supply161(0);auto it=std::find_if(a.supply_watches161[0].begin(),a.supply_watches161[0].end(),[&](const auto&r){return r.worker==sample.worker;});
  need89(a.ai_supply_builder161(0,w)&&it!=a.supply_watches161[0].end()&&it->last_progress==a.ai_clock,"Moving/changed supply order was cancelled");};
 for(int kind=0;kind<3;++kind)progress(kind);
 for(int kind=0;kind<5;++kind){auto*w=reset();a.ai_clock=sample.last_progress+480;
  if(kind==0)a.u_set_status_flag(w,unit_t::status_flag_loaded);
  if(kind==1)a.u_set_status_flag(w,unit_t::status_flag_disabled);
  if(kind==2)a.u_set_status_flag(w,unit_t::status_flag_order_not_interruptible);
  if(kind==3){w->order_type=a.get_order_type(Orders::ConstructingBuilding);w->order_state=3;}
  if(kind==4)w->current_build_unit=find89(UnitTypes::Terran_Command_Center,0);
  auto order=w->order_type;auto queued=w->build_queue.front();a.ai_recover_supply161(0);
  need89(w->order_type==order&&!w->build_queue.empty()&&w->build_queue.front()==queued,"Paid/disabled/loaded supply order was cancelled");
  need89(std::none_of(a.supply_watches161[0].begin(),a.supply_watches161[0].end(),[&](const auto&r){return r.worker==sample.worker;}),"Ineligible supply watch survived");}
 {auto*w=reset();auto stale=unit_id(sample.worker.index(),(sample.worker.generation()+1)% (1u<<unit_id::generation_bits));a.supply_watches161[0].front().worker=stale;a.supply_watches161[0].front().last_progress=0;a.ai_clock=sample.last_progress+480;a.ai_recover_supply161(0);
  need89(a.ai_supply_builder161(0,w),"Stale generation cancelled reused live unit");need89(std::none_of(a.supply_watches161[0].begin(),a.supply_watches161[0].end(),[&](const auto&r){return r.worker==stale;}),"Stale supply identity survived");}
 {auto*w=reset();a.ai_clock=sample.last_progress+479;a.ai_recover_supply161(0);need89(a.ai_supply_builder161(0,w),"Supply watch fired early");a.ai_clock=sample.last_progress+480;
  const int minerals=a.st.current_minerals[0],gas=a.st.current_gas[0];a.ai_recover_supply161(0);
  need89(w->build_queue.empty()&&w->order_type->id==Orders::Stop,"Stationary unpaid supply reservation was not released");need89(a.st.current_minerals[0]==minerals&&a.st.current_gas[0]==gas,"Unpaid supply cancellation changed resources");}
 {reset();auto hash=sync89();++a.supply_watches161[0].front().last_progress;need89(sync89()!=hash,"Supply timing omitted from sync hash");}
 for(int invalid=0;invalid<4;++invalid){reset();auto&watch=a.supply_watches161[0].front();if(invalid==0)watch.type=0;if(invalid==1)watch.last_progress=a.ai_clock+1;if(invalid==2)watch.target={-1,-1};if(invalid==3)a.supply_watches161[0].push_back(watch);bool rejected=false;try{a.ai_validate_supply_watches161();}catch(...){rejected=true;}need89(rejected,"Malformed supply watch accepted");}
 restore_game(saved);std::cout<<"PASS supply guards: progress/target/type, unpaid480-frame threshold, paid/disabled/loaded states, stale generation, mode/profile, hash and malformed records\n";
}
static int supply_recovery_test161(const std::string&maps,const std::string&snapshots){
 const int start=checks89;
 for(int test=0;test<2;++test){const char*layout=test?"near":"across";int first=test?2:1,second=test?1:2;
  setup161(maps+"/duel161-"+layout+".scx",first,second,0,3);
  auto old=supply_read161(snapshots+"/baseline-"+layout+"-"+std::to_string(first)+"-"+std::to_string(second)+"-0-3.sav");need89(old.at(8)==24,"Supply reproduction must be genuine160 schema24");restore_game(old);auto&a=*g_campaign;
  need89(a.supply_recovery161&&a.supply_watches161[0].empty(),"Legacy save did not migrate to fresh recovery policy");
  int race=int(a.st.players[0].race),supply=a.st.supply_available[0][race].integer_part(),attacks=a.towns[0].attacks;
  for(int f=0;f<240;++f)native_step();need89(!a.supply_watches161[0].empty(),"Natural stale placement was not watched");
  auto mid=save_game();need89(mid.at(8)==25,"Supply watch not written in schema25");auto midHash=sync89();
  if(test==0)supply_guards161(mid);
  restore_game(mid);need89(sync89()==midHash,"Partial supply wait changed after restore");
  const auto tracked=a.supply_watches161[0].front().worker;
  std::vector<uint64_t> hashes;
  for(int f=0;f<6000&&!g_ui->outcome;++f){native_step();if(g_ui->st.current_frame%24==0)g_ui->poll_events();hashes.push_back(sync89());
   if((test==1&&f<144)||f%240==239){auto*w=a.get_unit(tracked);std::cout<<"WATCH frame="<<a.st.current_frame<<" clock="<<a.ai_clock<<" supply="<<a.st.supply_available[0][race].integer_part()<<" eligible="<<a.ai_supply_builder161(0,w)<<" rows="<<a.supply_watches161[0].size();
    if(w)std::cout<<" pos="<<w->position.x<<","<<w->position.y<<" order="<<int(w->order_type->id)<<" state="<<w->order_state<<" noint="<<a.u_order_not_interruptible(w)<<" nobrk="<<a.u_iscript_nobrk(w)<<" target="<<w->order_target.pos.x<<","<<w->order_target.pos.y<<" type="<<(w->build_queue.empty()?-1:int(w->build_queue.front()->id))<<" dep="<<a.ai_minerals_depleted160(0);
    for(const auto&r:a.supply_watches161[0])if(r.worker==tracked)std::cout<<" age="<<a.ai_clock-r.last_progress<<" anchor="<<r.position.x<<","<<r.position.y<<" rtarget="<<r.target.x<<","<<r.target.y<<" rtype="<<r.type;std::cout<<"\n";}
  }
  need89(a.st.supply_available[0][race].integer_part()>supply,"Natural supply deadlock did not recover");
  need89(a.towns[0].attacks>attacks,"Stock attacks did not resume after supply recovery");
  std::cout<<"RECOVERED {\"race\":"<<first<<",\"oldSupply\":"<<supply<<",\"supply\":"<<a.st.supply_available[0][race].integer_part()<<",\"oldAttacks\":"<<attacks<<",\"attacks\":"<<a.towns[0].attacks<<",\"frames\":"<<hashes.size()<<"}\n";
  restore_game(mid);for(size_t f=0;f<hashes.size();++f){native_step();if(g_ui->st.current_frame%24==0)g_ui->poll_events();need89(sync89()==hashes[f],"Supply recovery save continuation diverged");}
 }
 close_game();std::cout<<"SUPPLY161 {\"passed\":true,\"checks\":"<<checks89-start<<",\"natural160StallsRecovered\":2,\"schema\":25}\n";return 0;
}
