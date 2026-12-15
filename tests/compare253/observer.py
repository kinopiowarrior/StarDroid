"""Instrument a private engine copy. This is never linked into the Android build."""
import sys,subprocess
from pathlib import Path
base=Path(__file__).resolve().parent
out=Path(sys.argv[1]).resolve()
tests=Path(sys.argv[2]).resolve()/'tests' if len(sys.argv)>2 else base.parent
subprocess.run([sys.executable,tests/'compare252_followup/instrument.py',out],check=True)
trace=out/'tests/campaign_trace.cpp'
s=trace.read_text()
s=s.replace('for(int i=0;i<limit&&!g_ui->outcome&&g.ai_error.empty();++i)native_step();',r'''
    require_ok(!try_empty,"diagnostic shortcut disabled");
    if(std::getenv("SD_TEST_HARD253")) {
        command(52,1,0,0,0);require_ok(g.hard_campaign_ai217,"Hard Campaign unavailable");
    }
    std::ofstream events(prefix+".waves");
    events<<"tick\towner\tevent\tstage\tgoal\trequested\tmembers\tadvancing\tengaged\n";
    std::array<int,8> last{},start{};
    auto observe=[&](int p,const char* event) {
        const auto& a=g.region_policy112s[p];
        int count=0,advancing=0,engaged=0;
        for(int n:g.towns[p].wave)count+=n;
        const auto& group=g.ai_town(p,a.attack_town).attackers;
        for(auto id:group)if(auto* u=g.get_unit(id)) {
            if(u->owner!=p||g.unit_dying(u))continue;
            auto order=u->order_type->id;
            if(order==Orders::AttackMove||order==Orders::HealMove)++advancing;
            if(u->order_target.unit&&g.unit_target_is_enemy(u,u->order_target.unit))++engaged;
        }
        events<<g.ai_clock<<'\t'<<p<<'\t'<<event<<'\t'<<a.staging_region<<'\t'<<a.target_region<<'\t'
              <<count<<'\t'<<group.size()<<'\t'<<advancing<<'\t'<<engaged<<'\n';
    };
    for(int i=0;i<limit&&!g_ui->outcome&&g.ai_error.empty();++i){
        native_step();
        for(int p=0;p<8;++p){
            const auto& a=g.region_policy112s[p];
            if(a.attack_phase!=last[p] || (a.attack_phase && a.started!=start[p])){
                observe(p,!a.attack_phase?"clear":a.attack_phase==1?"stage":"launch");
                last[p]=a.attack_phase;start[p]=a.started;
            }
        }
    }
    events.close();require_ok(events.good(),"wave write failed");
    g.ai_validate_regions112();g.ai_validate_assaults158();''')
assert 'wave write failed' in s
trace.write_text(s)
