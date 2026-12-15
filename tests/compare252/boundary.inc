// Only the starting state and ordinary orders are supplied. The two engines
// make all movement, impact, interruption and visibility decisions themselves.
if(kind>=1500&&kind<=1503){
    auto* l=place(a,0,start);
    auto* r=place(b,1,goal);
    l->hp=r->hp=fp8::integer(n);
    l->shield_points=r->shield_points=fp8::integer(0);
    l->ground_weapon_cooldown=l->air_weapon_cooldown=0;
    r->ground_weapon_cooldown=r->air_weapon_cooldown=kind-1500;
    unit(l,Orders::AttackUnit,r);unit(r,Orders::AttackUnit,l);
    l->order_process_timer=r->order_process_timer=0;
}else if(kind>=1510&&kind<1560){
    const Orders orders[]={Orders::CastPlague,Orders::CastStasisField,Orders::CastEMPShockwave,Orders::CastPsionicStorm,Orders::CastEnsnare};
    int id=(kind-1510)/10,second=kind%10;
    const int casters[]={46,71,9,67,45};
    auto* target=place(b,1,goal);
    auto* x=place(casters[id],0,start+xy(0,-55));
    auto* y=place(casters[second],0,start+xy(0,55));
    x->energy=y->energy=fp8::integer(200);
    unit(x,orders[id],target);unit(y,orders[second],target);
    x->order_process_timer=0;y->order_process_timer=n-1;
    if(a==1)point(target,Orders::Move,goal+xy(-196,84));
    if(a>1)g.set_remove_timer(target,a);
    place(0,0,goal+xy(-77,-28));place(37,1,goal+xy(74,36));
}else if(kind>=1570&&kind<=1573){
    auto* rider=place(b,1,goal);
    auto* ship=place(kind%2?11:69,1,goal+xy(36+7*n,0));
    auto* attacker=place(a,0,start);
    unit(attacker,Orders::AttackUnit,rider);
    attacker->order_process_timer=0;
    unit(rider,Orders::EnterTransport,ship);
    if(kind>=1572)point(ship,Orders::Move,goal-xy(136,29));
}else if(kind==1580||kind==1581) {
    auto* depot=place(a==7?106:a==41?131:154,0,start);
    auto* field=place(176,11,goal);
    g.set_unit_resources(field,b);
    if(kind==1581){auto*next=place(177,11,goal+xy(0,112));g.set_unit_resources(next,19);}
    xy mid=(field->position+depot->position)/2;
    for(int j=0;j<n;++j){
        auto*u=place(a,0,mid+xy((j/3)*48,(j%3-1)*48));
        u->worker.target_resource_unit=field;u->worker.target_resource_position=field->position;
        unit(u,Orders::MoveToMinerals,field);
    }
}else
