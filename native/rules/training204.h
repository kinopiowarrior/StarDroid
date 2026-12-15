// Included inside namespace bwgame once state_functions is complete.
#pragma once
inline bool hero_rules204::allow_training(const state_functions& world, const unit_t* producer,
                                           const unit_type_t* product) {
    const hero_entry* hero=hero_definition(product->id);
    if (!hero || int(product->id)!=hero->id || !world.unit_is(producer,hero_producer(hero->race))
        || !world.u_grounded_building(producer) || world.unit_is_researching(producer)
        || world.unit_is_upgrading(producer) || world.hero_reserved(producer->owner,product->id)) return false;
    return world.hero_missing_requirement(producer->owner,*hero)==UnitTypes::None;
}
