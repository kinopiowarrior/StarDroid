#pragma once
static void dump(play_ui &g, unit_t *u, int frame) {
    // The PC viewer is player 0. Seeds always carry the unmodified
    // simulation data. After setup report the script registers and the
    // exact image mode selected by the renderer for this viewer.
    auto mode = [&](const image_t* im) {
#ifdef SD_PRE_249
        return im->modifier;
#else
        if (!frame || std::getenv("SD_RAW_249")) return im->modifier;
        return g.draw_modifier249(im, u->owner != 0 && g.unit_is_undetected(u,0), g.unit_sprite_class249(u,false));
#endif
    };
    auto base=[](const image_t* im){
#ifdef SD_PRE_249
        return im->frame_index_base;
#else
        return im->animation_base249();
#endif
    };
    auto pose=[](const image_t* im){
#ifdef SD_PRE_249
        return im->frame_index;
#else
        return im->animation_frame249();
#endif
    };
    uint32_t d[84] = {};
    for (unsigned j = 2; j < 84; ++j) {
        if (j == 3 || j == 26 || j == 27 || j == 28 || j == 29 || j == 30 || j == 31 || j == 32 || j == 60 ||
            j == 61)
            continue;
        g.eud95_read_unit_dword(g.eud95_unit_pointer(u) + j * 4, d[j]);
    }
    d[0] = u->sprite ? (int(u->sprite->sprite_type->id) | (int(u->sprite->elevation_level) << 16)) : 0;
    d[8] = (d[8] & 0xff00ffffu) | (uint32_t(uint8_t(u->flingy_turn_rate.raw_value)) << 16);
    // Reserve two trace slots for pending commands even when the queue is empty.
    d[29]=d[30]=d[79]=d[80]=d[81]=d[82]=0;
    if (!u->order_queue.empty()) {
        d[81] = g.eud95_unit_pointer(u->order_queue.front().target.unit);
        auto &q = u->order_queue.front();
        d[29] = unsigned(q.order_type->id) + 1;
        d[30] = q.target.position.x + (q.target.position.y << 16);
    }
    d[3] = u->sprite ? u->sprite->position.x + (u->sprite->position.y << 16) : 0;
#if defined(SD_AUDIT251) && !defined(SD_PRE251)
    auto *primary = g.primary_record251(u->sprite);
#else
    auto *primary = u->sprite ? u->sprite->main_image : nullptr;
#endif
    if ((frame == 0 || std::getenv("SD_POSES")) && primary) {
        auto *im = primary;
        auto state = im->iscript_state;
        g.iscript_prepare_raw98(state);
        d[26] = state.raw_header98 | ((state.program_counter & 65535) << 16);
        d[27] = (state.return_address & 65535) | (state.animation << 16) | (state.wait << 24);
        d[28] = int(im->image_type->id) | (im->flags << 16);
        d[31] = (base(im) & 65535) | ((pose(im) & 65535) << 16);
        d[32] = (im->frame_index_offset & 255) | ((mode(im) & 255) << 8) | ((im->modifier_data1 & 255) << 16) |
                (unsigned(im->modifier_data2 & 255) << 24);
    }
    d[1] = g.eud95_unit_pointer(u);
    // The PC resource byte records an active gatherer. Compare that
    // native flag directly, independently of the count of waiting workers.
    if (g.ut_resource(u))
        d[52] = (d[52] & 0xffffffu) | (uint32_t(u->building.resource.is_being_gathered) << 24);
    d[60] = g.st.current_minerals[0];
    d[61] = g.st.current_gas[0];
    d[63] = g.us_hidden(u);
    if (range_size(u->order_queue) > 1) {
        auto it = u->order_queue.begin();
        ++it;
        d[82] = g.eud95_unit_pointer(it->target.unit);
        d[79] = unsigned(it->order_type->id) + 1;
        d[80] = it->target.position.x + (it->target.position.y << 16);
    }
    if (frame == 0) {
        for (auto *im : ptr(u->sprite->images)) {
            auto state = im->iscript_state;
            g.iscript_prepare_raw98(state);
            printf("+ %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", int(im == primary),
                   int(im->image_type->id), im->flags, im->modifier, int(im->frame_index_offset), im->offset.x,
                   im->offset.y, int(state.raw_header98), int(state.program_counter & 65535),
                   int(state.return_address & 65535), state.animation, state.wait, int(im->frame_index_base),
                   int(im->frame_index), im->modifier_data1, im->modifier_data2, int(u->sprite->flags));
        }
    }
    printf("@ %d %u %d %d ", frame, unsigned(g.st.lcg_rand_state), g.st.order_timer_counter,
           g.st.secondary_order_timer_counter);
    for (auto v : d)
        printf("%08x", v);
    if (frame && std::getenv("SD_LAYERS")) {
        for (auto* im : ptr(u->sprite->images)) {
            check(im->grp && im->grp->has_frame105(im->frame_index),"Unsafe drawable image");
            auto state=im->iscript_state;
            g.iscript_prepare_raw98(state);
            printf(" %d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", int(im->image_type->id),
                int(im->flags)&66, int(mode(im)), int(im->frame_index_offset)&255,
                int(im->offset.x)&255, int(im->offset.y)&255, int(state.animation), int(state.wait),
                int(base(im))&65535, int(pose(im))&65535, int(im==primary));
        }
    }
    puts("");
}
