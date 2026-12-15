from pathlib import Path
import struct,sys
sys.path.insert(0,str(Path.cwd()/'tests'))
from create_gameplay113 import scenario
from create_ums_fixtures89 import unit,trigger,condition,action,chunk,mpq
def placed(type_id,x,state):
    record=bytearray(unit(type_id,0,x,240,type_id+1))
    struct.pack_into('<H',record,12,state)
    struct.pack_into('<H',record,26,state)
    return record
data=scenario(False)
off=0
chunks={}
while off<len(data):
    name,size=struct.unpack_from('<4sI',data,off)
    chunks[name.decode()]=data[off+8:off+8+size]
    off+=8+size
chunks['UNIT']=placed(16,320,1)+placed(103,520,2)+placed(37,720,2)
chunks['TRIG']=trigger([condition(22)],[action(14,time=3,modifier=7)])+trigger([condition(1,comparison=10),condition(12,count=1)],[action(26,value=7,modifier=7)])
out=Path(sys.argv[1])/'selectors-cloak.scx'
out.write_bytes(mpq(b''.join(chunk(k,v) for k,v in chunks.items())))
