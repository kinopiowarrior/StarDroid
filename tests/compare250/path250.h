// Full saved movement plan for each seeded actor, including internal waypoints.
// Emit just the bytes in use. Never compare the pool address or unused tail.
static void export_path250(const unit_t* u) {
    auto* p = u && u->sprite ? u->path : nullptr;
    if (!p) { puts("P -"); return; }
    auto byte = [](unsigned v){printf("%02x",v&255u);};
    auto word = [&](unsigned v){byte(v); byte(v>>8);};
    auto pos = [&](xy v){word(v.x);word(v.y);};
    printf("P ");
    pos(p->source);pos(p->next);pos(p->destination);
    word(p->creation_frame);word(unsigned(p->creation_frame)>>16);
    byte(p->state_flags);byte(p->delay);
    byte(p->full_long_path_size);byte(p->long_path.size());byte(p->current_long_path_index);
    byte(p->short_path.size());byte(p->current_short_path_index);
    for(auto v : p->short_path)pos(v);
#if defined(SD_AUDIT251) && !defined(SD_PRE251)
    for (size_t i=0;i<p->long_path.size();++i) word(p->region_id251(i));
#else
    for(auto* region : p->long_path)word(region ? region->index : 0);
#endif
    puts("");
}
