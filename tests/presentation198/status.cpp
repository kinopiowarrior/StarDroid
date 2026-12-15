#define main historical136
#include "../native_unit_status136.cpp"
#undef main

int main(int argc,char** argv) {
  try {
    need(argc==2,"Expected installed archive directory");
    const fs::path data=argv[1];
    open_archive(0,(data/"StarDat.mpq").string()); open_archive(1,(data/"BrooDat.mpq").string());
    open_archive(2,(data/"patch_rt.mpq").string()); open_archive(3,(data/"StarCraft.mpq").string());
    openbw_init_campaign(640,480,1); g_ui->fog_player=-1;
    auto spawn=[](UnitTypes type,int owner,xy p) {
      auto* u=g_ui->create_completed_unit(g_ui->get_unit_type(type),p,owner);
      need(u && u->sprite,"Could not create installed unit");return u;
    };
    int me=g_ui->my_player;
    auto* factory=spawn(UnitTypes::Terran_Factory,me,{1024,1024});
    auto* shop=spawn(UnitTypes::Terran_Machine_Shop,me,{1216,1024});
    g_ui->u_unset_status_flag(shop,unit_t::status_flag_completed);
    factory->secondary_order_type=g_ui->get_order_type(Orders::BuildAddon);
    factory->current_build_unit=shop;shop->remaining_build_time=shop->unit_type->build_time/2;
    status(factory); need(openbw_production_kind()==6 && openbw_production_icon()==int(shop->unit_type->id),"Factory add-on icon/mode");
    need(std::atoi(g_ui->build_status())==50,"Add-on progress");
    shop->remaining_build_time=shop->unit_type->build_time+120;
    need(std::atoi(g_ui->build_status())==0,"Unbounded negative progress");
    status(shop);need(openbw_production_kind()==4 && std::atoi(g_ui->build_status())==0,"Construction panel");
    g_ui->u_set_status_flag(shop,unit_t::status_flag_completed);
    shop->building.researching_type=g_ui->get_tech_type(TechTypes::Spider_Mines);
    shop->building.upgrade_research_time=shop->building.researching_type->research_time/2;
    need(openbw_production_kind()==2 && openbw_production_icon()==int(shop->building.researching_type->icon),"Research icon/mode");
    need(std::atoi(g_ui->build_status())==50,"Research progress");
    auto* templar=spawn(UnitTypes::Protoss_High_Templar,(me+1)%8,{1344,1024});
    status(templar);std::string details=g_ui->unit_details();
    std::istringstream fields(details);std::string field;
    for(int col=0;col<4;++col)std::getline(fields,field,'\t');
    need(field=="-1" && g_ui->card_text.find("Energy")==std::string::npos,"Enemy caster energy disclosed");
    auto* ut=const_cast<unit_type_t*>(templar->unit_type);
    ut->hitpoints=fp8::integer(10000);status(templar);
    need(g_ui->card_text.find("HP ")==std::string::npos,"Oversized health text");
    auto* hatch=spawn(UnitTypes::Zerg_Hatchery,me,{640,800});
    g_ui->u_unset_status_flag(hatch,unit_t::status_flag_completed);
    hatch->build_queue.push_back(g_ui->get_unit_type(UnitTypes::Zerg_Lair));
    status(hatch);
    need(g_ui->wire_display_type(hatch)->id==UnitTypes::Zerg_Lair,"Displayed building morph type");
    need(openbw_production_kind()==4,"Morph panel");
    auto* dropship=spawn(UnitTypes::Terran_Dropship,me,{1000,640});
    auto* marine=spawn(UnitTypes::Terran_Marine,me,{1010,640});
    g_ui->unit_load_target(dropship,marine);status(dropship);
    need(!std::string(g_ui->cargo_status()).empty() && std::string(g_ui->build_status()).empty(),"Cargo ownership of panel");
    std::cout<<"PASS installed add-on icon/progress, construction, research, morph display, cargo, enemy energy, bounded readouts\n";
  }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
