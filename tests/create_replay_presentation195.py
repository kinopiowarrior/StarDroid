"""Build a redistributable single-player center/wait/pause/victory scenario for the replay regression."""
from pathlib import Path
import struct
import sys
from create_ums_fixtures89 import action, chunk, condition, mpq, scenario, trigger
data = scenario('settings')
position = 0
sections = {}
while position < len(data):
    name, size = struct.unpack_from('<4sI', data, position)
    sections[name] = data[position + 8:position + 8 + size]
    position += 8 + size
sections[b'TRIG'] = trigger([condition(22)], [
    action(10, location=1), action(5), action(4, time=420),
    action(6), action(9, text=7), action(1)], owners=(0,))
Path(sys.argv[1]).write_bytes(mpq(b''.join(chunk(k.decode('ascii'),v) for k,v in sections.items())))
