"""Create normal units in the retail 1.16.1 allocator using free slots in four conditions.
Read a Weave seed on stdin. The executable and installation are supplied separately.
"""
import sys, json, struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'compare245'))
from duel import *

TYPES = (0,1,2,3,5,7,8,9,11,12,13,14,15,30,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,50,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,83,84,85,89,90,93,94,95,96,97,98,103,105,
         106,107,108,109,110,111,112,113,114,115,116,117,118,120,122,123,124,125,130,131,132,133,134,135,136,137,138,139,140,141,142,143,144,146,149,154,155,156,157,159,160,162,163,164,165,166,167,169,170,171,172,176,177,178,188)
fields = 'speed nextSpeed vx vy direction desired heading nextHeading flags destX destY wayX wayY faceX faceY splashIndex air ground repulse directionR gridX gridY activeFlags activeDir activeX activeY rng'.split()
def sample(kind,mode):
    restore(raw,*gs,50,layers,large=True)
    geo.install(uc,write,w)
    u=read(0x628438)
    if mode:
        write(u+0x38,1400);write(u+0x3c,600)
        write(u+0x40,789);write(u+0x44,-834)
        byte(u+0x4a,91);byte(u+0x4b,173)
        byte(u+0x21,250);byte(u+0x23,102)
        write(u+0x18,(333<<16)|444);write(u+0x1c,(333<<16)|444)
        w(u+0x130,7,2);w(u+0x138,381,2);w(u+0x13a,291,2)
        uc.mem_write(u+0x14c,bytes([0x0b if mode==3 else 0x53,71,12,13]))
    if mode==2:write(u+0x10,(900<<16)|900)
    rw(UC_X86_REG_ECX,kind)
    v=run(0x4a09d0,900,(900,0))
    assert v==u,(kind,mode,v,u)
    before=[*struct.unpack('<H',uc.mem_read(u+0x130,2)),*struct.unpack('<HH',uc.mem_read(u+0x138,4)),
            *uc.mem_read(u+0x14c,4)]
    write(0x51ca14,42)
    if read(u+0xdc)&4:
        rw(UC_X86_REG_ESI,u)
        run(0x453300,0,())
    return [*struct.unpack('<iiii',uc.mem_read(u+0x38,16)),*uc.mem_read(u+0x4a,2),
            uc.mem_read(u+0x21,1)[0],uc.mem_read(u+0x23,1)[0],uc.mem_read(u+0x20,1)[0],
            *struct.unpack('<HH',uc.mem_read(u+16,4)),*struct.unpack('<HHHH',uc.mem_read(u+24,8)),*before,*uc.mem_read(u+0x14c,4),read(0x51ca14)]
raw=[];layers=[];layer=[]
for line in sys.stdin:
    if line.startswith('+ '):layer.append(tuple(map(int,line.split()[1:])))
    if line.startswith('@ 0 '):
        initial,gs=seed(line)
        raw.append(initial);layers.append(layer);layer=[]
assert len(raw)==2
for kind in TYPES:
    for mode in range(4):
        print(kind,mode,*sample(kind,mode),flush=True)
