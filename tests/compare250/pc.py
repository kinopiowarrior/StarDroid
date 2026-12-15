"""Execute the same PC code and projection as compare249 with real pregame searches."""
import os, sys, struct, importlib.util
from pathlib import Path
here = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location('trace249', here.parent / 'compare249/pc.py')
pc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pc)
searches = int(os.getenv('SD_START_SEARCHES', '4'))
if not 0 <= searches <= 2048:
    raise ValueError('Unexpected number of pregame queries')

def before_first_frame():
    # Replay the original rectangular search and release its temporary list.
    # Use complete quadrants. This only affects search bookkeeping, never a unit,
    # its orders, RNG, terrain or the number of ticks simulated. Depth must balance.
    rect = 0x728050
    initial = pc.read(0x6d63ec)
    if pc.read(0x6bee64) or pc.read(0x6bee6c):
        raise ValueError('Live query at scenario setup')
    for j in range(searches):
        x, y = (j & 1)*1024, ((j>>1) & 1)*1024
        pc.uc.mem_write(rect, struct.pack('<4h', x,y,x+1024,y+1024))
        result = pc.run(0x42ff80,rect)
        if result != 0x6bb938 or pc.read(0x6bee6c) != 1 or pc.read(0x6bee70) != 0:
            raise ValueError('Unexpected search result buffer')
        pc.write(0x6bee64,pc.read(0x6bee70))
        pc.write(0x6bee6c,0)
    if pc.read(0x6d63ec) != initial+searches:
        raise ValueError('Search counter did not advance')

from inspect250 import Observer

if __name__ == '__main__':
    for row in sys.stdin:
        if row.startswith('! '):
            pc.play(row, sys.stdin, before_first_frame,Observer(pc))
