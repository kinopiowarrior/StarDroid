"""Create an isolated copy with logging and an opt-in diagnostic trial."""
from pathlib import Path
import shutil,sys
sd=Path(__file__).resolve().parents[2]
out=Path(sys.argv[1]).resolve()
out.mkdir(exist_ok=False,parents=True)
for d in ("native-engine","native"):
    shutil.copytree(sd/d,out/d)
(out/'vendor').mkdir()
for d in ("libsmacker","stb","puff","libgsm"):
    shutil.copytree(sd/'vendor'/d,out/'vendor'/d)
(out/'tests').mkdir()
shutil.copyfile(Path(__file__).with_name('campaign_trace.cpp'),out/'tests/campaign_trace.cpp')
p=out/'native-engine/web/campaign_ai.h'
data=p.read_bytes()
anchor=b'int at=t.pc,op=ai_read(t,1); if(t.done)return; ++a.opcodes;'
assert data.count(anchor)==1
p.write_bytes(data.replace(anchor,anchor+b'''
            ::record_instruction(ai_clock,t.id,t.owner,t.file,at,op,t.town_index,
                size_t(t.pc)<scripts[t.file].size()?int(scripts[t.file][t.pc]):-1);
            if(op==14 && retail_ai224()){
                const auto& plan=region_policy112s[t.owner];
                int count=0;
                for(int n:wave)if(n>0)count+=n;
                bool accepted=readiness224[t.owner]&accepted224;
                bool candidate=ai_attack_target112(t.owner,a.center,plan.target_expansion&&plan.repeat_attacks)!=nullptr;
                bool skip=::try_empty&&!melee_ai&&!count&&!accepted&&plan.target_region<0&&!plan.attack_phase;
                ::record_attack(ai_clock,t.id,t.owner,t.file,at,t.town_index,count,plan.target_region,accepted,candidate,skip);
                if(skip)continue;
            }'''))
