"""Add active Recall, self-destruction and ownership-transfer setups to the 246 PC probe."""
from pathlib import Path
import sys
field=Path(__file__).resolve().parents[1]/'compare246/field.cpp'
text=field.read_text()
key='    if(kind<10){'
assert text.count(key)==1
extra="""    if(kind==70){
        auto* caster=place(71,0,start);
        if(b)place(b,0,caster->position+xy(62,1));
        auto* first=place(a,0,goal);
        for(int k=1;k<n;++k)place(a,0,first->position+xy(48*(k%3-1),48*(k/3-1)));
        while(!caster->order_queue.empty())g.remove_queued_order(caster,&caster->order_queue.front());
        caster->order_type=g.get_order_type(Orders::CastRecall);caster->order_target.unit=nullptr;caster->order_target.pos=first->position;
        g.u_unset_status_flag(caster,unit_t::status_flag_iscript_nobrk);
        caster->order_state=1;caster->main_order_timer=1;caster->order_process_timer=0;
    }else if(kind==71){
        auto*u=place(a,0,start);
        g.set_unit_order(u,g.get_order_type(Orders::SelfDestructing));
        u->order_process_timer=b;
    }else if(kind==72){
        auto* caster=place(63,0,start);
        auto*target=place(a,1,goal);
        caster->energy=fp8::integer(200);unit(caster,Orders::CastMindControl,target);
        caster->order_process_timer=0;caster->order_signal=1;
    }else if(kind<10){"""
Path(sys.argv[1]).write_text(text.replace(key,extra))
