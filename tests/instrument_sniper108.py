#!/usr/bin/env python3
"""Add observation-only Sniper damage/terminal witnesses to a private snapshot."""
from pathlib import Path
import argparse

def instrument(path):
    text=path.read_text()
    if 'sniper_events108' in text:raise ValueError('Snapshot is already instrumented')
    def add(anchor, extra):
        nonlocal text
        if text.count(anchor)!=1:raise ValueError('Expected one observation anchor: '+anchor)
        text=text.replace(anchor,anchor+extra,1)
    add('namespace bwgame {', '''
// SNIPER108_OBSERVATION: test-only observations, outside serialized state.
inline bool sniper_capture108=false;
inline std::vector<std::array<int64_t,36>> sniper_events108;
''')
    add('\tvoid bullet_deal_damage(const bullet_t* b, unit_t* target, int damage_divisor) {', '''
        if(sniper_capture108 && target->owner==0 && int(target->unit_type->id)==1) {
            const auto* source=b->bullet_owner_unit;
            sniper_events108.push_back({1,st.current_frame,get_unit_id(target).raw_value,target->hp.raw_value,0,
                source?int64_t(get_unit_id(source).raw_value):0,b->owner,source?int(source->unit_type->id):-1,
                source?source->position.x:-1,source?source->position.y:-1,int(b->weapon_type->id),0,0,target->position.x,target->position.y,
                b->weapon_type->damage_amount,b->weapon_type->damage_bonus,player_upgrade_level(b->owner,b->weapon_type->damage_upgrade),
                bullet_damage_amount(b,target).raw_value,unit_armor(target).raw_value,b->weapon_type->damage_type,target->unit_type->unit_size,
                st.eud95.damage_factors103.at(unsigned(b->weapon_type->damage_type)*5+1+unsigned(target->unit_type->unit_size)),damage_divisor,
                target->shield_points.raw_value,target->defensive_matrix_hp.raw_value,target->acid_spore_count,int(u_hallucination(target)),
                target->unit_type->armor,player_upgrade_level(target->owner,target->unit_type->armor_upgrade),
                source&&unit_ground_weapon(source)?int(unit_ground_weapon(source)->id):-1,b->weapon_type->max_range,b->hit_flags,
                int(target->unit_type->has_shield),b->weapon_type->hit_type,b->weapon_type->cooldown});
        }
''')
    add('\tvoid unit_deal_damage(unit_t* u, fp8 damage, unit_t* source_unit, int source_owner, bool reveal_source = true, bool notify = true) {', '''
        if(sniper_capture108 && u->owner==0 && int(u->unit_type->id)==1)
            sniper_events108.push_back({2,st.current_frame,get_unit_id(u).raw_value,u->hp.raw_value,damage.raw_value,
                source_unit?int64_t(get_unit_id(source_unit).raw_value):0,source_owner,source_unit?int(source_unit->unit_type->id):-1,
                source_unit?source_unit->position.x:-1,source_unit?source_unit->position.y:-1,-1,0,0,u->position.x,u->position.y});
''')
    add('\tvoid kill_unit(unit_t* u) {', '''
        if(sniper_capture108 && u->owner==0 && int(u->unit_type->id)==1)
            sniper_events108.push_back({3,st.current_frame,get_unit_id(u).raw_value,u->hp.raw_value,0,0,-1,-1,-1,-1,-1,0,0,u->position.x,u->position.y});
''')
    add('\t\tcase 2: // defeat', '''
            if(sniper_capture108 && owner==0)
                sniper_events108.push_back({4,st.current_frame,0,0,0,0,owner,-1,-1,-1,-1,st.eud95.current,int64_t(rt.current_action_index),0,0});
''')
    path.write_text(text)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--engine',type=Path,required=True)
    instrument(p.parse_args().engine)
