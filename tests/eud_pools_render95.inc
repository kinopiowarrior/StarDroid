// Included after the ordinary native UMS harness. All pools are installed.
static void render_pools95() {
    auto& pool=g_ui->st.sprites_container;
    need89(pool.allocation_limit==70536&&pool.size==70536,"Renderer fixture has no full EUD sprite pool");
    need89(!pool.free_list.empty(),"Renderer fixture exhausted its sprite pool");
    auto* high=&pool.free_list.back();
    need89(high->index==70535,"Replacement sprite tail did not retain the highest appended index");
    // Allocate the actual highest native slot without creating65,536 visible
    // sprites. Removing this free node preserves the order of every other one.
    pool.free_list.erase(pool.free_list.iterator_to(*high));pool.free_list.push_front(*high);
    auto* building=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Supply_Depot),{1024,1024},0);
    need89(building&&building->sprite==high&&building->sprite->index==70535,"Native creation did not use the high sprite slot");
    auto id=g_ui->get_unit_id(building);g_ui->fog_player=-1;
    g_ui->current_selection_clear();g_ui->current_selection_add(building);g_ui->on_selection(false);g_ui->center_on(building->sprite->position);
    auto before=sync89();render89();need89(sync89()==before,"Growing sprite render caches changed the simulation hash");
    for(size_t n:{g_ui->current_selection_sprites_set.size(),g_ui->fog_hidden_sprite.size(),g_ui->cloak_shimmer_sprite.size(),g_ui->fog_frozen_sprite.size(),g_ui->fog_snapshots.size()})
        need89(n>=70536&&n<=decltype(g_ui->st.sprites_container)::maximum_size,"A sprite-index renderer cache kept its legacy bound");
    need89(g_ui->current_selection_sprites_set[70535]==nullptr,"High sprite selection cache was not cleared after draw");
    g_ui->snapshot_fog_sprite(building->sprite);
    need89(g_ui->fog_snapshots[70535].valid&&!g_ui->fog_snapshots[70535].images.empty(),"High sprite fog snapshot was not recorded");
    std::vector<uint8_t> pixels(size_t(g_ui->screen_width)*g_ui->screen_height);
    g_ui->draw_fog_snapshot(building->sprite,pixels.data(),g_ui->screen_width);
    need89(std::any_of(pixels.begin(),pixels.end(),[](uint8_t p){return p!=0;}),"High sprite fog snapshot produced no pixels");
    need89(sync89()==before,"High sprite frozen rendering changed simulation state");
    bool rejected=false;try{g_ui->ensure_sprite_ui_capacity95(70537);}catch(const std::exception&){rejected=true;}
    need89(rejected&&g_ui->fog_snapshots.size()==70536,"Renderer accepted an out-of-pool sprite index");
    save_roundtrip89();building=g_ui->get_unit(id);
    need89(building&&building->sprite->index==70535,"High sprite identity changed after save restoration");
    need89(g_ui->fog_snapshots.size()==70536&&g_ui->fog_snapshots[70535].valid,"High sprite fog snapshot was truncated by save restoration");
    before=sync89();render89();need89(sync89()==before,"Restored high-sprite rendering changed the simulation hash");
    std::cout<<"PASS appended sprite renderer: actualslot70535, selection/fog/cloak cachecapacity, frozenpixels, strictbound, saveidentity, renderhashpurity\n";
}
