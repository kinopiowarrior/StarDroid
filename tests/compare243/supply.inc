// Compare a single change to the current and completed counters. The case
// starts from a fixed baseline, and never steps or serializes this synthetic unit.
static int supply243(char** argv) {
#include "compare236/init.inc"
    configure243(g,argv[3]);
    auto* v=make(U::Terran_Marine,1,{1104,960});
    for(int mode=0;mode<9;++mode)for(int i=0;i<228;++i) {
        const int p=mode==6?11:1;
        const int count=mode==3||mode==5||mode==7?-1:1;
        const bool score=mode==0||mode==2||mode==5||mode==6;
        const bool complete=mode!=1 && mode!=7 && mode!=8;
        const int next=i==59?44:i==97?103:mode==8?47:37;
        v->owner=p;
        v->unit_type=g.get_unit_type(U(i));
        v->status_flags=(complete?1u:0u)|(mode==2?0x40000000u:0u);
        v->build_queue.clear();
        if(g.unit_is_egg(v))v->build_queue.push_back(g.get_unit_type(U(next)));
        auto& s=g.st;
        s.unit_counts[p][U(i)]=s.completed_unit_counts[p][U(i)]=10;
        s.non_building_counts[p]=s.building_counts[p]=s.factory_counts[p]=10;
        s.completed_non_building_counts[p]=s.completed_building_counts[p]=s.completed_factory_counts[p]=10;
        s.total_non_buildings_ever_completed[p]=s.total_buildings_ever_completed[p]=10;
        s.unit_score[p]=s.building_score[p]=20000;
        for(int z=0;z<3;++z)s.supply_used[p][z].raw_value=s.supply_available[p][z].raw_value=100;
        g.increment_unit_counts(v,count);
        if(complete)g.add_completed_unit(v,count,score);
        printf("S %d %d %d %d %d %d %u %d",mode,i,p,count,int(complete),int(score),unsigned(v->status_flags),next);
        for(auto x:{s.unit_counts[p][U(i)],s.non_building_counts[p],s.building_counts[p],s.factory_counts[p],
                    s.completed_unit_counts[p][U(i)],s.completed_non_building_counts[p],s.completed_building_counts[p],
                    s.completed_factory_counts[p],s.total_non_buildings_ever_completed[p],s.total_buildings_ever_completed[p],
                    s.unit_score[p],s.building_score[p]})printf(" %d",int(x));
        for(int z=0;z<3;++z)printf(" %d %d",int(s.supply_used[p][z].raw_value),int(s.supply_available[p][z].raw_value));
        puts("");
    }
    return 0;
}
