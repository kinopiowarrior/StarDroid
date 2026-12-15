#pragma once
// Real imported GRP/palette rendering; simulation state and visibility are held
// fixed while comparing the target-feedback pixels. Included by the host suite.
static void fog_target79(const char* broodwar) {
 load(broodwar,502);step(4);openbw_render(0);
 unit_t* building=nullptr;for(auto* u:units(U::Terran_Bunker,7))if(u->position.x>512&&u->position.y>512){building=u;break;}
 auto marines=units(U::Terran_Marine,7);
 require(building&&!marines.empty(),"Fog target original units missing");auto* marine=marines.front();
 g_ui->set_unit_owner(marine,g_ui->my_player,false);
 g_ui->current_selection.clear();g_ui->screen_pos=building->position-xy(320,200);
 g_ui->clamp_viewport();
 int viewer=g_ui->fog_player;unsigned mask=1u<<viewer;
 for(auto& t:g_ui->st.tiles){t.explored&=~mask;t.visible|=mask;}
 building->sprite->visibility_flags=mask;
 g_ui->snapshot_fog_sprite(building->sprite,building);
 building->sprite->visibility_flags=0;
 require(g_ui->unit_frozen_by_fog(building),"Fixture building is not in explored fog");
 size_t width=g_ui->screen_width,height=g_ui->screen_height;
 const auto start=g_ui->st.current_frame;
 auto scene=[&](bool flash,int elapsed=0){
  g_ui->rescue_flashes.clear();g_ui->fog_flashes223.clear();
  if(flash)g_ui->flash_target(building);
  for(auto& f:g_ui->rescue_flashes)f.second.start=start-elapsed;
  for(auto& f:g_ui->fog_flashes223)f.second=start-elapsed;
  std::vector<uint8_t> pixels(width*height,1);g_ui->draw_sprites(pixels.data(),width);return pixels;
 };
 // Issue the actual attack-target input against the remembered building.
 g_ui->current_selection_add(marine);g_ui->ui_now=1000;g_ui->pending_targ=g_ui->T_ATTACK;
 g_ui->issue_target(building->position);
 auto key=g_ui->fog_key223(g_ui->fog_snapshots[building->sprite->index].observed);
 require(g_ui->fog_flashes223.count(key),"Attack command did not flash remembered building");
 g_ui->fog_flashes223.clear();
 // Right-click/touch default orders use the same target cue.
 g_ui->campaign_control_lock=false;g_ui->paused=false;g_ui->targeting=false;g_ui->menu=0;g_ui->flash_start=-1;
 native_window::event_t click{};click.type=native_window::event_t::type_mouse_button_down;click.button=3;
 click.mouse_x=building->position.x-g_ui->screen_pos.x;click.mouse_y=building->position.y-g_ui->screen_pos.y;
 require(g_ui->handle_game_input(click)&&g_ui->fog_flashes223.count(key)&&g_ui->fog_flashes223.at(key)==start,
         "Default order did not flash the remembered building");
 g_ui->current_selection.clear();
 auto checksum=openbw_checksum();auto plain=scene(false),targeted=scene(true);
 require(openbw_checksum()==checksum,"Target-circle rendering altered simulation state");
 require(plain!=targeted,"Fogged enemy building does not show a targeting circle");
 int red=g_ui->img.selection_colors[16+3];require(red>=0,"Targeting did not resolve red palette entry");
 auto isRed=[&](int c){return std::find(g_ui->img.selection_colors.begin()+16,g_ui->img.selection_colors.begin()+24,c)!=g_ui->img.selection_colors.begin()+24;};
 size_t redPixels=0;for(size_t i=0;i<plain.size();++i)if(plain[i]!=targeted[i]&&isRed(targeted[i]))++redPixels;
 require(redPixels>10,"Fogged enemy targeting circle is not red");
 require(scene(true,7)==plain&&scene(true,15)==targeted&&scene(true,31)==plain,
         "Fogged target blink timing/lifetime differs from visible targets");
 // Compare the actual snapshot body and ring pixels to prove the body occludes
 // the back of the ring, rather than displaying feedback on top of the building.
 g_ui->fog_flashes223.clear();
 std::vector<uint8_t> body(width*height,1),ring(width*height,1),combined(width*height,1);
 g_ui->draw_fog_snapshot(building->sprite,body.data(),width);
 g_ui->draw_selection_circle(building->sprite,building,ring.data(),width);
 g_ui->flash_target(building);g_ui->draw_fog_snapshot(building->sprite,combined.data(),width);
 size_t covered=0,exposed=0;
 for(size_t i=0;i<body.size();++i)if(isRed(ring[i])){
  if(body[i]!=1&&!isRed(body[i])&&combined[i]==body[i])++covered;
  if(body[i]==1&&isRed(combined[i]))++exposed;
 }
 require(covered>0&&exposed>0,"Target ring is not both exposed below and occluded by the remembered body");
 // An explored tile without a remembered image must not disclose a structure.
 auto snapshot=g_ui->fog_snapshots[building->sprite->index];
 g_ui->fog_snapshots[building->sprite->index].valid=false;
 require(scene(false)==scene(true),"Target feedback reveals a never-seen building");
 g_ui->fog_snapshots[building->sprite->index]=snapshot;g_ui->remembered_slots223.insert(building->sprite->index);
 for(auto& t:g_ui->st.tiles)t.explored|=mask;
 require(scene(false)==scene(true),"Target feedback reveals an unexplored building");
 for(auto& t:g_ui->st.tiles)t.explored&=~mask;
 // Losing sight deselects even a remembered building.
 auto unselected=scene(false);g_ui->current_selection_add(building);g_ui->prune_selection();
 require(g_ui->current_selection.empty() && scene(false)==unselected,"Selection survived loss of sight");
 // Live enemies retain the same target feedback.
 building->sprite->visibility_flags=mask;
 require(scene(false)!=scene(true),"Visible enemy target circle regressed");
 // Enemy mobile units disappear in fog even if a previous click still flashes.
 g_ui->set_unit_owner(marine,1,false);warp(marine,building->position+xy(160,0));marine->sprite->visibility_flags=mask;
 g_ui->flash_unit=g_ui->get_unit_id(marine);g_ui->ui_now=1000;
 auto mobile=[&](bool flash){g_ui->rescue_flashes.clear();if(flash)g_ui->flash_target(marine);std::vector<uint8_t> p(width*height,1);g_ui->draw_sprites(p.data(),width);return p;};
 require(mobile(false)!=mobile(true),"Mobile fixture does not display a visible on-screen target circle");
 marine->sprite->visibility_flags=0;
 require(mobile(false)==mobile(true),"Target circle discloses an enemy mobile unit through fog");
 std::cout<<"PASS fogged enemy target: attack/default-order input, red pixels below remembered building, blink/expiry and selection loss, visible targets and no unseen/mobile information leak\n";
 close_game();
}
