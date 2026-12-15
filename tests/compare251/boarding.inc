// Test a still-living spell target disappearing into a moving transport.
// The unit, the carrier and the caster all receive ordinary orders.
if (kind>=1400 && kind<1440) {
    const int k=kind-1400;
    auto* rider=place(b,1,goal);
    auto* transport=place((k%10&1)?69:11,1,goal+xy(30+n*7,0));
    auto* actor=place(a,0,start);
    unit(rider,Orders::EnterTransport,transport);
    if(k%10&2)point(transport,Orders::Move,goal-xy(155,55));
    actor->energy=fp8::integer(200);
    const Orders orders[]={Orders::CastDisruptionWeb,Orders::CastPlague,Orders::CastEnsnare,Orders::AttackUnit};
    unit(actor,orders[k/10],rider);
    actor->order_process_timer=0;
}else
