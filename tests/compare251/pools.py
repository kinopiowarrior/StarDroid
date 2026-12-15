"""Repeat crowded formations with the full classic sprite and image capacity."""
import runpy,sys
from pathlib import Path
f=runpy.run_path(str(Path(__file__).with_name('flight.py')))
pc=f['pc']
# Opening actor layers are placed in a separate address range by compare244.
# Deduct them from the global capacities. Dynamic images can use free slots
# left by those actors once their layers retire.
pc.uc.mem_map(0x1400000,0x80000)
def opening():
    u=pc.read(0x628430)
    sprites=set();images=set()
    def inspect(sp):
        if not sp or sp in sprites:return
        sprites.add(sp)
        im=pc.read(sp+28)
        while im:
            if im in images:raise ValueError('Duplicate seed layer')
            images.add(im)
            im=pc.read(im+4)
    while u:
        inspect(pc.read(u+12))
        part=pc.read(u+112)
        if part:inspect(pc.read(part+12))
        u=pc.read(u+4)
    if pc.read(0x64debc):raise ValueError('Expected no initial shots')
    pc.uc.mem_write(*pc.links(0x57eb68,0x57eb70,0x1400000,64,5000-len(images)))
    pc.uc.mem_write(*pc.links(0x63fe30,0x63fe34,0x1450000,36,2500-len(sprites)))
    pc.uc.mem_write(*pc.links(0x64eed8,0x64eedc,0x1470000,112,100))
    f['m']['opening']()
if __name__=='__main__':
    for row in sys.stdin:
        if row.startswith('! '):pc.play(row,sys.stdin,opening,f['Flights'](pc))
