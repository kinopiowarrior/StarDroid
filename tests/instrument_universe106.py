#!/usr/bin/env python3
"""Install observation-only Universe startup hooks in an isolated prepared tree."""
from pathlib import Path
import argparse
a=argparse.ArgumentParser();a.add_argument('--engine',type=Path,required=True);args=a.parse_args();p=args.engine
s=p.read_text();assert 'UNIVERSE106TRACE' not in s
watch='(st.eud95.current==0x1a1b3648u||st.eud95.current==0x1a4f8828u||st.eud95.current==0x1a1d9b04u||st.eud95.current==0x193019f4u)'
def insert(anchor,replacement):
 global s
 assert s.count(anchor)==1,(anchor,s.count(anchor));s=s.replace(anchor,replacement)
insert('    if(c.unk==0x4353)value&=uint32_t(c.location);', '''#ifdef STARDROID_UNIVERSE106_TRACE
    if('''+watch+''')std::fprintf(stderr,"UNIVERSE106TRACE CONDITION frame=%d owner=%d node=%08x cp=%08x address=%08x raw=%08x mask=%08x compare=%u expected=%08x group=%08x unit=%u\\n",st.current_frame,owner,st.eud95.current,st.eud95.cp,eud95_address(c.group,c.unit_id,owner),value,unsigned(c.location),unsigned(c.num_n),unsigned(c.count_n),unsigned(c.group),unsigned(c.unit_id));
#endif
    if(c.unk==0x4353)value&=uint32_t(c.location);''')
insert('    if(address==0x6509b0u){e.cp=merge(e.cp);return;}', '''    if(address==0x6509b0u){
#ifdef STARDROID_UNIVERSE106_TRACE
        if(merge(e.cp)==0xffff1571u)std::fprintf(stderr,"UNIVERSE106TRACE CP frame=%d owner=%d node=%08x old=%08x input=%08x mask=%08x result=%08x\\n",st.current_frame,e.owner,e.current,e.cp,value,mask,merge(e.cp));
#endif
        e.cp=merge(e.cp);return;}''')
insert('        uint32_t flags=eud95_read_bytes(address+2376,4);','''        uint32_t flags=eud95_read_bytes(address+2376,4);
#ifdef STARDROID_UNIVERSE106_TRACE
        if('''+watch+''')std::fprintf(stderr,"UNIVERSE106TRACE NODE frame=%d owner=%d node=%08x cp=%08x flags=%08x\\n",st.current_frame,owner,address,e.cp,flags);
#endif''')
insert('                    if(a.type>59)eud95_fault("action opcode",uint32_t(a.type));','''#ifdef STARDROID_UNIVERSE106_TRACE
                    if('''+watch+''')std::fprintf(stderr,"UNIVERSE106TRACE ACTION frame=%d owner=%d node=%08x index=%u cp=%08x type=%u location=%08x time=%08x player=%08x amount=%08x unit=%u modifier=%u maskmark=%04x\\n",st.current_frame,owner,address,index,e.cp,unsigned(a.type),unsigned(a.location),unsigned(a.time_n),unsigned(a.group_n),unsigned(a.group2_n),unsigned(a.extra_n),unsigned(a.num_n),unsigned(a.unk));
#endif
                    if(a.type>59)eud95_fault("action opcode",uint32_t(a.type));''')
insert('    if(auto* p=eud95_blob(address,4)){uint32_t old=eud95_le(p),next=merge(old);', '\n'.join([
'    if(auto* p=eud95_blob(address,4)){uint32_t old=eud95_le(p),next=merge(old);',
'#ifdef STARDROID_UNIVERSE106_TRACE',
'        if(address==0x19301b50u||address==0x19301b68u||address==0x1a1b3654u||address==0x1a3949d8u||address==0x1a394a20u||(address==0x192aeb70u&&next!=old))std::fprintf(stderr,"UNIVERSE106TRACE WRITE frame=%d owner=%d node=%08x target=%08x old=%08x input=%08x mask=%08x result=%08x\\n",st.current_frame,e.owner,e.current,address,old,value,mask,next);',
'#endif',
'']))
p.write_text(s)
