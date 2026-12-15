#!/usr/bin/env python3
"""Observe the already-rejected placement state in an isolated prepared copy."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
s=a.engine.read_text();assert 'BOUNCE107_STALL' not in s
for direction,step in [('right','inc'),('up','dec'),('left','dec'),('down','inc')]:
    anchor=f'if ({step} <= 0) error("Unsupported unit placement: non-advancing collision search ({direction})");'
    assert s.count(anchor)==1
    hook='''if (STEP <= 0) {
                        std::fprintf(stderr,"BOUNCE107_STALL {\\"direction\\":\\"DIRECTION\\",\\"frame\\":%d,\\"owner\\":%d,\\"trigger\\":%u,\\"pendingType\\":%u,\\"pendingDimensions\\":[%d,%d,%d,%d],\\"candidateAxis\\":%d,\\"blockerType\\":%u,\\"blockerPosition\\":[%d,%d],\\"cachedBounds\\":[%d,%d,%d,%d],\\"liveDimensions\\":[%d,%d,%d,%d],\\"query\\":[%d,%d,%d,%d],\\"alignedStep\\":%d,\\"maxWidth\\":%d,\\"maxHeight\\":%d}\\n",st.current_frame,st.eud95.owner,st.eud95.current,unsigned(u->unit_type->id),u->unit_type->dimensions.from.x,u->unit_type->dimensions.from.y,u->unit_type->dimensions.to.x,u->unit_type->dimensions.to.y,AXIS,unsigned(n->unit_type->id),n->sprite->position.x,n->sprite->position.y,n->unit_finder_bounding_box.from.x,n->unit_finder_bounding_box.from.y,n->unit_finder_bounding_box.to.x,n->unit_finder_bounding_box.to.y,n->unit_type->dimensions.from.x,n->unit_type->dimensions.from.y,n->unit_type->dimensions.to.x,n->unit_type->dimensions.to.y,search_bb.from.x,search_bb.from.y,search_bb.to.x,search_bb.to.y,STEP,game_st.max_unit_width,game_st.max_unit_height);
                        error("Unsupported unit placement: non-advancing collision search (DIRECTION)");
                    }'''.replace('STEP',step).replace('DIRECTION',direction).replace('AXIS','x' if direction in ('right','left') else 'y')
    s=s.replace(anchor,hook)
a.engine.write_text(s)
