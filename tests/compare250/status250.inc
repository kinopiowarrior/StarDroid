// Paired status cooldowns, including the update on which the effect ends.
// The clock parameter n is the remaining duration at the opening.
if(kind>=1100 && kind<=1117) {
    auto* target=place(a,0,start);
    auto* other=place(b,1,goal);
    if(kind==1100 || kind==1101) {
        if(kind==1101)g.make_unit_hallucination(target);
        g.set_remove_timer(target,n);
    }
    if(kind==1102 || kind==1103) {
        check(g.use_stim_pack(target),"Cannot stim this actor");
        target->stim_timer=n;
    }
    if(kind==1103 || kind==1104 || kind==1113) {
        g.ensnare_unit(target);target->ensnare_timer=n;
    }
    if(kind==1105 || kind==1113 || kind==1114 || kind==1116) {
        g.plague_unit(target);target->plague_timer=n;
    }
    if(kind==1106 || kind==1114 || kind==1115) {
        g.stasis_unit(target);target->stasis_timer=n;
    }
    if(kind==1107) {g.lockdown_unit(target);target->lockdown_timer=n;}
    if(kind==1108) {g.maelstrom_unit(target);target->maelstrom_timer=n;}
    if(kind==1109 || kind==1115 || kind==1116) {
        target->defensive_matrix_hp=fp8::integer(250);
        target->defensive_matrix_timer=n;
        g.create_defensive_matrix_image(target);
    }
    if(kind==1110) {
        for(int j=0;j<5;j++)g.add_acid_spore(target);
        int i=0;for(auto& timer:target->acid_spore_time)if(timer)timer=n+i++;
    }
    if(kind==1111)g.blind_unit(target,1);
    if(kind==1112)g.parasite_unit(target,1);
    if(kind==1117) {g.irradiate_unit(target,nullptr,1);target->irradiate_timer=n;}
    if(kind==1100 || kind==1101 || dy<sy)
        point(target,Orders::Move,start+xy(-212,78));
    else point(target,Orders::AttackMove,goal);
    unit(other,Orders::AttackUnit,target);
} else
