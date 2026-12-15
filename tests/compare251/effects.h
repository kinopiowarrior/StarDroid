#pragma once
static bool effect_primary251(const sprite_t* s, const image_t* im) {
#ifdef SD_PRE251
    return im==s->main_image;
#else
    return s->primary251(im);
#endif
}
// Independent effect sprites have their own list and lifetime. Compare
// in traversal order. The primary tag uses a slot, never a drawable guess.
static void effects251(play_ui& g) {
    printf("E");
    for(auto *t : ptr(g.st.active_thingies)) {
        // Keep the hidden UI cursor in both lists as the insertion anchor.
        if(t==&g.st.active_thingies.front())continue;
        auto *s=t->sprite;
        check(s,"Effect with no sprite");
        printf(" %d,%d,%d,%d",int(s->sprite_type->id),int(s->elevation_level),
            int(s->position.x)&65535,int(s->position.y)&65535);
        for(auto* im:ptr(s->images)) {
            check(im->grp && im->grp->has_frame105(im->frame_index),"Undrawable effect");
            auto a=im->iscript_state;
            g.iscript_prepare_raw98(a);
            printf(",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",int(im->image_type->id),
                int(im->flags)&66,int(im->modifier),int(im->frame_index_offset)&255,
                int(im->offset.x)&255,int(im->offset.y)&255,int(a.animation),int(a.wait),
                int(im->animation_base249())&65535,int(im->animation_frame249())&65535,
                int(effect_primary251(s,im)),int(a.raw_header98)&65535,int(a.program_counter)&65535);
        }
    }
    puts("");
}

#ifdef SD_FLIGHT251
static void projectiles251(play_ui &g) {
    printf("B");
    for(auto *b:ptr(g.st.active_bullets)) {
        auto byte=[](auto v){return unsigned(v)&255;};
        auto pos=[](xy p){return uint32_t(uint16_t(p.x))|(uint32_t(uint16_t(p.y))<<16);};
        const uint32_t words[]={
            uint32_t(b->hp.raw_value),pos(b->move_target.pos),pos(b->next_movement_waypoint),pos(b->next_target_waypoint),
            byte(b->movement_flags),byte(b->heading.raw_value),byte(b->flingy_turn_rate.raw_value),byte(b->next_velocity_direction.raw_value),
            uint32_t(b->flingy_type->id),byte(b->flingy_movement_type),pos(b->position),uint32_t(b->exact_position.x.raw_value),
            uint32_t(b->exact_position.y.raw_value),uint32_t(b->flingy_top_speed.raw_value),uint32_t(b->current_speed.raw_value),
            uint32_t(b->next_speed.raw_value),uint32_t(b->velocity.x.raw_value),uint32_t(b->velocity.y.raw_value),
            uint32_t(uint16_t(b->flingy_acceleration.raw_value)),byte(b->current_velocity_direction.raw_value),
            byte(b->desired_velocity_direction.raw_value),byte(b->owner),byte(b->bullet_state),byte(b->order_signal),
            pos(b->bullet_target_pos),uint32_t(b->weapon_type->id),byte(b->remaining_time),byte(b->hit_flags),byte(b->remaining_bounces),
            unsigned(b->bullet_owner_unit!=nullptr),unsigned(b->bullet_target!=nullptr),unsigned(b->prev_bounce_unit!=nullptr)
        };
        char sep=' ';
        for(auto n:words){printf("%c%u",sep,n);sep=',';}
        if(auto* s=b->sprite) {
            printf(",%d,%d,%u",int(s->sprite_type->id),int(s->elevation_level),pos(s->position));
            for(auto* im:ptr(s->images)){
                check(im->grp && im->grp->has_frame105(im->frame_index),"Undrawable projectile");
                auto a=im->iscript_state;
                g.iscript_prepare_raw98(a);
                printf(",%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",int(im->image_type->id),
                    int(im->flags)&66,int(im->modifier),int(im->frame_index_offset)&255,
                    int(im->offset.x)&255,int(im->offset.y)&255,int(a.animation),int(a.wait),
                    int(im->animation_base249())&65535,int(im->animation_frame249())&65535,
                    int(effect_primary251(s,im)),int(a.raw_header98)&65535,int(a.program_counter)&65535);
            }
        }
    }
    puts("");
}
#endif
