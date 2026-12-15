// Host-only detail. Keep the ordinary replay hash streams unchanged.
for (auto* b : ptr(s.active_bullets)) {
    auto *t=b->bullet_target;
    cross<<"B "<<s.current_frame<<" "<<int(b->weapon_type->id)<<" "<<int(b->bullet_state)
         <<" "<<b->bullet_target_pos.x<<" "<<b->bullet_target_pos.y
         <<" "<<(t?replay_slot(t->index):0)<<" "<<(t?t->position.x:0)<<" "<<(t?t->position.y:0)
         <<" "<<int(b->index)<<" "<<b->position.x<<" "<<b->position.y<<"\n";
}
for(auto* u:ptr(s.visible_units)) {
    if(u->plague_timer || u->ensnare_timer || u->stasis_timer || u->maelstrom_timer || u->irradiate_timer)
        cross<<"S "<<s.current_frame<<" "<<replay_slot(u->index)<<" "<<int(u->plague_timer)
             <<" "<<int(u->ensnare_timer)<<" "<<int(u->stasis_timer)
             <<" "<<int(u->maelstrom_timer)<<" "<<int(u->irradiate_timer)<<"\n";
}
