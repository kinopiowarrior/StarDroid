// Focused native counter/resource checks; this is separate from map gameplay.
static void resource_checks97(){
 auto original=net_save();unit_t* authored=nullptr;
 for(auto* u:ptr(g_ui->st.player_units[11]))if(u->map_owner==207&&u->unit_type->id==UnitTypes::Resource_Mineral_Field_Type_2){need96(!authored,"Ambiguous Zombie extended mineral");authored=u;}
 need96(authored&&authored->position==xy(7841,4113)&&authored->building.resource.resource_count==2000,"Original Zombie resource did not retain position/amount/owner");
 need96(g_campaign->u_invincible(authored)&&g_campaign->eud95_extended_counter_unit95(authored),"Original resource lost invincibility/raw-owner accounting");
 const uint32_t live=0x582324+177*48+207*4,completed=0x584de4+177*48+207*4;
 need96(g_campaign->eud95_read(live)==uint32_t(g_ui->st.unit_counts[3][UnitTypes(194)]),"Rawowner live-count alias differs");
 need96(g_campaign->eud95_read(completed)==uint32_t(g_ui->st.completed_unit_counts[3][UnitTypes(194)]),"Rawowner completed-count alias differs");
 const auto oldLive=g_campaign->eud95_read(live),oldCompleted=g_campaign->eud95_read(completed);
 auto neutralTotals=[](){const auto& s=g_ui->st;return std::make_tuple(s.supply_used[11],s.supply_available[11],s.factory_counts[11],s.completed_factory_counts[11],s.non_building_counts[11],s.building_counts[11],s.completed_non_building_counts[11],s.completed_building_counts[11],s.total_non_buildings_ever_completed[11],s.total_buildings_ever_completed[11],s.unit_score[11],s.building_score[11]);};const auto oldNeutralTotals=neutralTotals();
 const auto neutralLive=g_ui->st.unit_counts[11][UnitTypes(177)],neutralCompleted=g_ui->st.completed_unit_counts[11][UnitTypes(177)];
 auto* resource=g_campaign->create_completed_unit(g_ui->get_unit_type(UnitTypes(177)),xy(512,512),11);need96(resource,"Focused resource creation failed");
 g_campaign->u_set_status_flag(resource,unit_t::status_flag_invincible);g_campaign->set_unit_resources(resource,2000);g_campaign->eud95_adopt_supply_owner95(resource,207);
 need96(neutralTotals()==oldNeutralTotals,"Resource adoption altered neutral supply/aggregate/score totals");
 need96(resource->owner==11&&resource->map_owner==207,"Resource raw owner indexed native player lists");
 need96(g_ui->st.unit_counts[11][UnitTypes(177)]==neutralLive&&g_ui->st.completed_unit_counts[11][UnitTypes(177)]==neutralCompleted,"Resource polluted neutral counts");
 need96(g_campaign->eud95_read(live)==oldLive+1&&g_campaign->eud95_read(completed)==oldCompleted+1,"Resource birth did not project type counters");
 auto* worker=g_campaign->create_completed_unit(g_ui->get_unit_type(UnitTypes::Terran_SCV),xy(512,576),0);need96(worker,"Focused worker creation failed");
 g_campaign->unit_gather_resources_from(worker,resource);
 need96(worker->worker.resources_carried==8&&resource->building.resource.resource_count==1992,"Extended mineral cannot be mined normally");
 const uint32_t resourceId=g_ui->get_unit_id(resource).raw_value;auto snapshot=net_save();auto world=world89();net_restore(snapshot);need96(world89()==world,"Extended resource changed across save");
 resource=nullptr;for(auto* u:ptr(g_ui->st.player_units[11]))if(g_ui->get_unit_id(u).raw_value==resourceId)resource=u;
 need96(resource&&resource->map_owner==207&&resource->building.resource.resource_count==1992,"Restored resource identity/amount differs");
 g_campaign->set_unit_owner(resource,0,false);need96(resource->owner==0&&resource->map_owner==0,"Real transfer retained raw extended identity");
 need96(g_campaign->eud95_read(live)==oldLive&&g_campaign->eud95_read(completed)==oldCompleted,"Transfer failed to reverse virtual type counters");
 auto* depleted=g_campaign->create_completed_unit(g_ui->get_unit_type(UnitTypes(177)),xy(512,640),11);need96(depleted,"Focused depleted resource creation failed");
 g_campaign->u_set_status_flag(depleted,unit_t::status_flag_invincible);g_campaign->set_unit_resources(depleted,7);g_campaign->eud95_adopt_supply_owner95(depleted,207);
 worker=find89(UnitTypes::Terran_SCV,0);need96(worker,"Restored mining worker missing");const auto deathsBefore=g_campaign->deaths[3][194];
 g_campaign->unit_gather_resources_from(worker,depleted);need96(g_ui->unit_dying(depleted)&&worker->worker.resources_carried==7,"Extended mineral depletion did not destroy resource normally");
 need96(g_campaign->deaths[3][194]==deathsBefore+1,"Resource depletion did not project raw-owner death alias");g_campaign->destroy_unit(depleted);
 need96(g_campaign->eud95_read(live)==oldLive&&g_campaign->eud95_read(completed)==oldCompleted,"Resource destruction failed to reverse projected counters");
 need96(neutralTotals()==oldNeutralTotals,"Resource lifecycle altered neutral supply/aggregate/score totals");
 for(unsigned type:{176u,177u,178u,188u})for(unsigned owner:{12u,207u,255u}){
  need96(g_campaign->eud97_resource_record97(UnitTypes(type),owner,16,2,100,16),"Valid invincible resource record rejected");
  need96(g_campaign->eud95_validate_supply_owner95(g_ui->get_unit_type(UnitTypes(type)),owner),"Bounded resource type-count projection rejected");
 }
 need96(!g_campaign->eud97_resource_record97(UnitTypes(177),207,16,2,0,16),"Dying raw-owner resource admitted");
 need96(!g_campaign->eud97_resource_record97(UnitTypes(177),207,24,2,100,24),"Hallucinated raw-owner resource admitted");
 need96(!g_campaign->eud97_resource_record97(UnitTypes::Terran_Marine,207,16,2,100,16),"Active raw-owner combat unit admitted");
 need96(!g_campaign->eud97_resource_record97(UnitTypes(177),207,0,2,100,0),"Vulnerable raw-owner resource admitted");
 net_restore(original);
}
