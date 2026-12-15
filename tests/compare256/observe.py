"""Add opt-in position records to a temporary observer, outside Android code."""
from pathlib import Path
import subprocess,sys
obs=Path(sys.argv[2])
subprocess.run([sys.executable,Path(__file__).resolve().parents[1]/'compare255/observe.py',*sys.argv[1:]],check=True)
p=obs/'tests/recheck.cpp'
s=p.read_text()
key='  auto& st=g.st;'
assert s.count(key)==1
p.write_text(s.replace(key,key+'''
  if (j<=260 && getenv("SD_POSITIONS256")) {
    for (int p=0;p<8;p++)for(auto* u:ptr(g.st.player_units[p])) {
      if (!u->sprite || g.unit_dying(u))continue;
      fprintf(stderr,"POS256 %d %d %d %d %d %d %d\\n", j,
       int(g.get_unit_id(u).raw_value)&2047,p,int(u->unit_type->id),
       int(u->position.x),int(u->position.y),int(u->order_type->id));
    }
  }'''))
# Include queued jobs and slot identities in the campaign continuation check.
s=p.read_text()
key=' for(auto&t:g.threads){mix(t.id);'
assert s.count(key)==1
p.write_text(s.replace(key,''' for(int owner=0;owner<8;++owner){
  mix(g.jobs256[owner].size());
  for(auto& job:g.jobs256[owner]){
   mix(job.type);mix(job.priority);mix(job.base);mix(job.guard);
   mix(job.amount);mix(job.kind);mix(job.region);
  }
  for(auto& v:g.reinforcements256[owner]){
   mix(v.producer.raw_value);mix(v.slot);mix(v.type);mix(v.region);
  }
  for(auto& v:g.resource_guards97[owner]){
   mix(v.producer.raw_value);mix(v.slot256);mix(v.unit.raw_value);mix(v.wake);mix(v.deaths);
  }
 }
'''+key))
