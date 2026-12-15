import sys,shutil
from pathlib import Path
src,out=[Path(x).resolve() for x in sys.argv[1:3]]
out.mkdir(exist_ok=False,parents=True)
for name in ['native','native-engine','vendor/libsmacker','vendor/stb','vendor/puff','vendor/libgsm']:
 shutil.copytree(src/name,out/name)
(out/'tests').mkdir()
shutil.copyfile(Path(__file__).with_name('play.cpp'),out/'tests/play.cpp')
p=out/'native/campaign_attack253.h'
s=p.read_text()
key='const auto route=campaign_route_for253(owner,origin);'
assert s.count(key)==1
s=s.replace(key,'auto seed=st.lcg_rand_state; '+key+'\n    ::log_route(*this,owner,origin.x,origin.y,seed,route.stage,route.goal);')
p.write_text(s)
p=out/'native-engine/web/campaign_ai.h'
s=p.read_text()
key='int at=t.pc,op=ai_read(t,1); if(t.done)return; ++a.opcodes;'
assert s.count(key)==1
p.write_text(s.replace(key,key+'\n            ::log_op(ai_clock,t.id,t.owner,t.file,at,op);'))
