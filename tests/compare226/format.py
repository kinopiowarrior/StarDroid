"""Render the numeric cursor results, with counters and the two packet fields observed in native fog trials."""
import sys
from pathlib import Path
fog=iter(s for s in Path(sys.argv[1]).read_text().splitlines() if s.startswith('f '))
print('row scenario actor requested mode target owner flags hp256 energy native_packet native_error bytes actor_flags target_stasis pc_order pc_error pc_direct_sound pc_ack pc_remembered pc_live native_remembered native_live'.replace(' ','\t'))
for num,line in enumerate(sys.stdin,1):
    r=list(map(int,line.split()))
    assert len(r)==20
    scenario,actor,requested,mode,target=r[:5]
    code=r[9]
    live=1 if r[11] in (12,13) else 0 if r[11] in (10,11) else -1
    mem=228 if live>=0 else -1
    if 7<=scenario<=10:
        s=next(fog).split()
        assert [int(k.split('=')[1]) for k in s[1:5]]==[actor,requested,target,code]
        mem=int(s[5].split('=')[1])
    print(num,*r,mem,live,sep='\t')
assert next(fog,None) is None
