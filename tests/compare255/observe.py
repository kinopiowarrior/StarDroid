"""Build a disposable observer. The pre-load seed is never compiled into the app."""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[2]
source,out=map(Path,sys.argv[1:3])
subprocess.run([sys.executable,root/'tests/compare254/observe.py',source,out],check=True)
p=out/'native-engine/bwgame.h'
s=p.read_text()
key='st.lcg_rand_state = 42;'
assert s.count(key)==1
p.write_text(s.replace(key,'st.lcg_rand_state = std::getenv("SD_INIT_SEED") ? uint32_t(std::stoul(std::getenv("SD_INIT_SEED"))) : 42;'))
(out/'tests/recheck.cpp').write_bytes((root/'tests/compare255/trace.cpp').read_bytes())
