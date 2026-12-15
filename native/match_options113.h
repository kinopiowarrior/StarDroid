#pragma once
// Match rules are selected before frame zero and shared by every peer/replay.
// 1: all hatcheries' larvae, 2: one larva per press, 4: starting harvest, 8: smart cast.
static void configure_match_options113(unsigned options) {
 if(options&~15u)throw std::runtime_error("Invalid Match Options");
 bwgame::game_load_functions rules(g_ui->st);rules.game_st.match_options113=options;
 g_ui->original_larvae_selection=!(options&1u);g_ui->single_larva_morph=(options&2u)!=0;
}
static void start_worker_harvesting113() {
 using namespace bwgame;
 if(!g_ui||(g_ui->game_st.match_options113&4u)==0||g_ui->st.current_frame!=0)return;
 // Never inject starting units or change computer/map-authored active orders.
 // Stable owner/unit order and distance/index ties produce identical starts.
 std::vector<unit_t*> workers;
 for(unsigned owner=0;owner<8;++owner)if(g_ui->st.players[owner].controller==player_t::controller_occupied)
  for(auto* u:ptr(g_ui->st.player_units[owner]))
   if(g_ui->ut_worker(u)&&g_ui->u_completed(u)&&!g_ui->unit_dying(u)&&!g_ui->us_hidden(u)
      &&!g_ui->unit_is_disabled(u)&&!u->order_target.unit&&u->order_queue.empty()
      &&(u->order_type==u->unit_type->human_ai_idle||u->order_type->id==Orders::PlayerGuard)
      &&!u->worker.resources_carried)workers.push_back(u);
 std::sort(workers.begin(),workers.end(),[](const unit_t* a,const unit_t* b){return a->index<b->index;});
 std::vector<std::pair<unit_t*,unsigned>> assigned;
 for(auto* worker:workers) {
  auto* depot=g_ui->find_nearest_active_resource_depot(worker);
  if(!depot||g_ui->xy_length(depot->sprite->position-worker->sprite->position)>384)continue;
  unit_t* best=nullptr;int bestScore=std::numeric_limits<int>::max();
  for(auto* mineral:ptr(g_ui->st.player_units[11])) {
   if(!g_ui->unit_is_mineral_field(mineral)||g_ui->unit_dying(mineral)||mineral->building.resource.resource_count<=0
      ||g_ui->xy_length(depot->sprite->position-mineral->sprite->position)>384||!g_ui->is_reachable(worker,mineral))continue;
   unsigned count=0;for(auto& entry:assigned)if(entry.first==mineral){count=entry.second;break;}
   int score=g_ui->xy_length(worker->sprite->position-mineral->sprite->position)+int(count)*64;
   if(!best||score<bestScore||(score==bestScore&&mineral->index<best->index)){best=mineral;bestScore=score;}
  }
  if(!best)continue;
  auto* order=g_ui->get_default_order(g_ui->default_action(worker),worker,best->sprite->position,best,nullptr);
  if(!order||!g_ui->unit_can_receive_order(worker,order,worker->owner))continue;
  g_ui->issue_order(worker,false,order,best);
  auto found=std::find_if(assigned.begin(),assigned.end(),[&](const auto& value){return value.first==best;});
  if(found==assigned.end())assigned.emplace_back(best,1);else ++found->second;
 }
}
