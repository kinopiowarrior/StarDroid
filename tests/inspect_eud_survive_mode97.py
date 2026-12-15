#!/usr/bin/env python3
"""Independently verify the original Survive map's explicit solo rejection."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--workspace',type=Path,required=True)
parser.add_argument('--output',type=Path,required=True)
args=parser.parse_args()
ROOT=args.workspace.resolve()
SOURCE = ROOT / 'work/maps97/cVp94t9G-EUD Survive 1.2.scx'
CHK = SOURCE.with_name(SOURCE.name + '.chk')
LOG = ROOT / 'work/maps97/final-internet/map6-solo.log'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    data, sections, pos = CHK.read_bytes(), {}, 0
    while pos + 8 <= len(data):
        tag, size = struct.unpack_from('<4sI', data, pos)
        pos += 8
        if size > len(data) - pos:
            break
        sections[tag] = data[pos:pos + size]
        pos += size
    trigger = sections[b'TRIG'][448 * 2400:449 * 2400]
    conditions = [struct.unpack_from('<3IH4BH', trigger, i * 20)
                  for i in range(16) if trigger[i * 20 + 15]]
    assert conditions == [(0, 0, 2, 0, 10, 12, 0, 0, 0),
                          (7, 18, 1, 215, 1, 3, 0, 0, 0)]
    owners = [i for i, enabled in enumerate(trigger[2372:2399]) if enabled]
    assert owners == [18]  # Force 1
    actions = [struct.unpack_from('<6IH4BH', trigger, 320 + i * 32)
               for i in range(64) if trigger[320 + i * 32 + 26]]
    assert [action[7] for action in actions] == [47, 9, 2]
    assert [action[1] for action in actions] == [509, 510, 0]
    strings = {}
    for number in (509, 510):
        offset = struct.unpack_from('<H', sections[b'STR '], number * 2)[0]
        strings[number] = sections[b'STR '][offset:].split(b'\0', 1)[0].decode('cp949')
    assert strings[509] == '싱글 플레이 불가능'
    assert '싱글' in strings[510] and '플레이 불가능' in strings[510]
    rect = struct.unpack_from('<4IHH', sections[b'MRGN'], 6 * 20)
    assert rect == (320, 5728, 352, 5880, 0, 0)
    markers = []
    for index in range(len(sections[b'UNIT']) // 36):
        row = sections[b'UNIT'][index * 36:(index + 1) * 36]
        x, y, unit_type = struct.unpack_from('<HHH', row, 4)
        if unit_type == 215 and rect[0] <= x <= rect[2] and rect[1] <= y <= rect[3]:
            markers.append(dict(index=index, x=x, y=y, owner=row[16]))
    assert [m['index'] for m in markers] == list(range(10, 15))
    assert [m['owner'] for m in markers] == list(range(5))
    assert list(sections[b'OWNR'][:5]) == [6] * 5
    assert list(sections[b'FORC'][:5]) == [0] * 5
    result_line = next(line for line in LOG.read_text().splitlines() if line.startswith('RESULT '))
    observed = json.loads(result_line[7:])
    assert observed['solo'] and observed['viewpoint'] == 0
    assert observed['frames'] == 32 and observed['outcome'] == 2
    assert not observed['ordinaryGameplayMoveVerified'] and not observed['saveContinuationVerified']
    receipt = dict(
        scope='Read-only independent CHK interpretation and final solo diagnostic log; no production edits or new native execution.',
        source=str(SOURCE.relative_to(ROOT)), source_sha256=sha(SOURCE),
        chk=str(CHK.relative_to(ROOT)), chk_sha256=sha(CHK),
        log=str(LOG.relative_to(ROOT)), log_sha256=sha(LOG),
        zero_based_trigger_index=448, trigger_sha256=hashlib.sha256(trigger).hexdigest(),
        trigger_owners=owners, condition_words=conditions, action_words=actions,
        decoded_strings=strings, location_id=7, location_rectangle=rect[:4],
        human_markers=markers, observed_solo_result=observed,
        diagnosis='Explicit authored single-player rejection: when Force1 has at most one type215 marker at location7, the map displays its single-play-not-possible warning and defeats Force1 at elapsed time2. Solo closes other human slots and excludes their placed markers. This run is not a native compatibility failure and provides no solo gameplay/save coverage.',
        source_setup='tests/native_eud_maps97.cpp load96 closes non-viewer human slots in solo mode; native-engine/bwgame.h should_create_units_for_this_player excludes closed slots.',
        passing_scope='Use separately validated multiplayer gameplay, save/replay and human viewpoints; do not call the rejected solo run a gameplay pass.')
    output = args.output.resolve()
    output.parent.mkdir(parents=True,exist_ok=True)
    receipt['analysisVerified']=True
    receipt['soloGameplayVerified']=False
    receipt['analysisScriptSha256']=sha(Path(__file__))
    output.write_text(json.dumps(receipt, ensure_ascii=False, indent=2) + '\n')
    print(json.dumps(dict(result='PASS', trigger=448, markers=len(markers), receipt=str(output))))


if __name__ == '__main__':
    main()
