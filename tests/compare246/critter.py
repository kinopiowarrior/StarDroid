"""Compare an isolated PC critter to its counterpart through a full Polypoid replay.

Supply StarCraft.exe, the slot trace and the visible list ranks. Pass the
controlled field seed on stdin. See run.sh for the terrain and exact commands.
"""
import sys
from pathlib import Path
native_trace=Path(sys.argv.pop(2))
prior_ranks=Path(sys.argv.pop(2))
from pc_orders import *

names=['x','y','order','phase','movementState','movementFlags','facing',
       'currentDirection','desiredDirection','nextDirection','speed','nextSpeed',
       'destinationX','destinationY','waypointX','waypointY','directionX','directionY',
       'fixedX','fixedY','velocityX','velocityY','status','orderX','orderY',
       'orderProcessTimer','mainOrderTimer','destinationTimer','collisionCounter','pathFlags']
layers=[]
for row in sys.stdin:
    if row.startswith('+ '):layers.append(tuple(map(int,row.split()[1:])))
    if row.startswith('@ 0 '):raw,gs=seed(row);break
# This seed draws direction 174 from source 48, giving the replay order's
# destination (931,3357). Use the starting facing and invincibility of slot 1646.
assert raw[25]&65535==90 and raw[19]&255==11 and gs[0]==159
assert (raw[10]&65535, raw[10]>>16)==(960,3344)
restore([raw],*gs,50,[layers],large=True)
geo.install(uc,write,w)
u=unit(1)
for off in (0x21,0x23,0x4a):byte(u+off,8)
write(u+0xdc,read(u+0xdc)|0x4000000)

def sample():
    def at(off):return r(u+off,1)
    def xy(off):return (r(u+off,2),r(u+off+2,2))
    return [*xy(40),at(77),at(78),at(151),at(32),at(33),at(74),at(75),at(35),read(u+56),read(u+60),
        *xy(16),*xy(24),*xy(28),read(u+44),read(u+48),*struct.unpack('<ii',uc.mem_read(u+64,8)),
        read(u+220),*xy(88),at(133),at(84),at(227),at(260),at(261)]

records=[]
for line in native_trace.open():
    if not line.startswith('D '):continue
    a=[int(s) for s in line.split()[1:]]
    assert a[0]==len(records) and a[11]==1646 and a[2]==90
    records.append(a[3:5]+a[8:10]+a[12:38])
assert len(records)==10248 and records[0][23:25]==[931,3357]
states=[];codes=[];timers=[];lookup={}
differences=collections.Counter()
first={}
# Two setup steps precede the first post-setup frame. This unit alone
# advances in the PC scene. No later movement, path or timers are imported.
for tick in range(-1,len(records)):
    write(0x57f23c,tick+2)
    advance(0x4ed000)
    advance(0x48c3d0)
    if tick<0:continue
    a=sample();b=records[tick]
    for name,v,other in zip(names,a,b,strict=True):
        if v!=other:
            differences[name]+=1
            first.setdefault(name,dict(frame=tick,pc=v,native=other))
    k=tuple(a)
    if k not in lookup:
        lookup[k]=len(states);states.append(a)
    codes.append(lookup[k]);timers.append(b[25])
# Scheduling on the full host depends on the position in the active list
# at each global 150-frame timer redistribution. Report every disagreement.
assert set(differences) <= {'orderProcessTimer'},(differences,first)
# Separately explain the timer using the rank observed on the preceding
# replay frame. This calculation never feeds the emulated executable.
ranks=dict(tuple(map(int,row.split())) for row in prior_ranks.open())
assert sorted(ranks)==list(range(8,len(records),150))
predicted=7
for frame,value in enumerate(timers):
    if frame in ranks:predicted=ranks[frame]%8
    if frame:predicted=(predicted-1)%9
    assert value==predicted,frame
result=dict(visibleListRanks=ranks,id='broken_tags',slot=1646,type=90,frames=len(records)-1,fields=names,
            initialIncludedInSeries=True,first=first,differences=differences,
            pcStates=states,pcStateIndex=codes,nativeOrderProcessTimer=timers)
print(json.dumps(result,separators=(',',':')))
