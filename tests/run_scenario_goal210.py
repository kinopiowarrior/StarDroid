#!/usr/bin/env python3
"""Exercise the goal board's production drawing method, optionally against retail BW Terran 3."""
import argparse
import shutil
import struct
import subprocess
import tempfile
from pathlib import Path

from run_room_picker199 import method

ROOT = Path(__file__).resolve().parents[1]
JAVA = ROOT / 'app/src/main/java/org/openbw/androidtest'


def read_hive_goal(path):
    data = path.read_bytes()
    sections = {}
    offset = 0
    while offset + 8 <= len(data):
        name, size = struct.unpack_from('<4sI', data, offset)
        sections[name] = data[offset+8:offset+8+size]
        offset += 8 + size
    triggers = sections[b'TRIG']
    strings = sections[b'STR ']
    for start in range(0, len(triggers), 2400):
        for action in range(start+320, start+2368, 32):
            if triggers[action+26] == 36 and struct.unpack_from('<H', triggers, action+24)[0] == 133:
                string_id = struct.unpack_from('<I', triggers, action+4)[0]
                pos = struct.unpack_from('<H', strings, 2*string_id)[0]
                label = strings[pos:strings.index(0, pos)].decode()
                return struct.unpack_from('<I', triggers, action+20)[0], label
    raise AssertionError('No hive kill goal found')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--scenario', type=Path, help='Original Ruins of Tarsonis scenario.chk')
    parser.add_argument('--layout', type=Path, help='Original rez/statlb.bin')
    args = parser.parse_args()
    goal, label = read_hive_goal(args.scenario) if args.scenario else (4, 'Zerg Hives Remaining')
    assert (goal, label) == (4, 'Zerg Hives Remaining')
    surface = (JAVA / 'NativeSurface.java').read_text()
    functions = '\n'.join(method(surface, s) for s in ['private String scenarioLabel(', 'private void drawScenarioGoal('])
    with tempfile.TemporaryDirectory(prefix='stardroid-goal-') as tmp:
        folder = Path(tmp)
        source = folder / 'ScenarioGoal210Test.java'
        source.write_text((ROOT/'tests/ScenarioGoal210Test.java.in').read_text().replace('/* production drawing */', functions))
        javac = shutil.which('javac')
        subprocess.run([javac, '-d', folder, source, JAVA/'UmsLeaderboard.java'], check=True)
        subprocess.run([str(Path(javac).with_name('java')), '-cp', folder, 'org.openbw.androidtest.ScenarioGoal210Test',
                        str(goal), label, str(args.layout.resolve()) if args.layout else ''], check=True)


if __name__ == '__main__':
    main()
