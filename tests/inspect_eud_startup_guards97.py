#!/usr/bin/env python3
"""Read-only evidence for unchanged literal-zero conditions in two original maps."""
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
STR_BASE = 0x191943C8
DEATHS = 0x58A364


def digest(data):
    return hashlib.sha256(data).hexdigest()


def chk_string(path):
    data = path.read_bytes()
    pos, strings = 0, None
    while pos + 8 <= len(data):
        tag, size = struct.unpack_from('<4sI', data, pos)
        pos += 8
        if size > len(data) - pos:
            # Protected originals can carry an unrelated malformed trailing
            # chunk. Only the fully bounded STR section is consumed here.
            break
        if tag in (b'STR ', b'STRx'):
            strings = data[pos:pos + size]
        pos += size
    assert strings is not None
    return strings


def node(data, address):
    offset = address - STR_BASE
    assert 0 <= offset <= len(data) - 2408
    conditions = []
    for i in range(16):
        c = struct.unpack_from('<3IH4BH', data, offset + 8 + i * 20)
        if not c[5]:
            break
        conditions.append(dict(location=c[0], player=c[1], amount=c[2], unit=c[3],
                               comparison=c[4], type=c[5], resource=c[6], flags=c[7],
                               internal=c[8],
                               effective_address=(DEATHS + c[1] * 4 + c[3] * 48) & 0xffffffff))
    actions = []
    for i in range(64):
        a = struct.unpack_from('<6IH4BH', data, offset + 328 + i * 32)
        if not a[7]:
            break
        actions.append(dict(type=a[7], operation=a[8], value=a[5],
                            target=(DEATHS + a[4] * 4 + a[6] * 48) & 0xffffffff))
    return dict(address=address, next=struct.unpack_from('<I', data, offset + 4)[0],
                conditions=conditions, actions=actions)


def main():
    cases = [
        dict(index=3, file='갓타워디펜스5V0.10.scx', current=0x19AC8D4C,
             previous=0x197D2958, variable=0x1962C6D8, limit=3,
             true_reset=0x19CD31F0, defeat=0x197CCF08, continuation=0x19B538F4),
        dict(index=10, file='gbgt7z7p-Personal Wall Defense VT5.scx', current=0x19421600,
             previous=0x19251478, variable=0x19240994, limit=4,
             true_reset=0x1944C3C0, defeat=0x19473E98, continuation=0x192FA730),
    ]
    results = []
    needle = bytes.fromhex('0000000027d7e9ff0000000000000a0f00000000')
    for case in cases:
        source = ROOT / 'work/maps97' / case['file']
        chk = source.with_name(source.name + '.chk')
        prefix = ROOT / f"work/maps97/third97/map{case['index']}-probe"
        live_path = prefix.with_name(prefix.name + '-strings.bin')
        state_path = prefix.with_name(prefix.name + '-state.txt')
        original, live = chk_string(chk), live_path.read_bytes()
        offset = case['current'] - STR_BASE + 8
        assert original[offset:offset + 20] == live[offset:offset + 20] == needle
        assert original.count(needle) == live.count(needle) == 1
        previous, current, reset, defeat = [node(live, case[key]) for key in
                                           ('previous', 'current', 'true_reset', 'defeat')]
        assert previous['next'] == current['address']
        assert previous['conditions'][0]['effective_address'] == case['variable']
        assert previous['conditions'][0]['amount'] == case['limit']
        assert previous['conditions'][0]['comparison'] == 1  # AtMost
        assert current['actions'][0]['target'] == current['address'] + 4
        assert current['actions'][0]['value'] == reset['address']
        assert reset['next'] == defeat['address']
        assert defeat['actions'][0]['type'] == 2  # Defeat
        assert defeat['next'] == current['next'] == case['continuation']
        variable = struct.unpack_from('<I', live, case['variable'] - STR_BASE)[0]
        assert variable == case['limit'] + 1
        results.append(dict(**case, source=str(source.relative_to(ROOT)),
                            source_sha256=digest(source.read_bytes()),
                            chk_sha256=digest(chk.read_bytes()),
                            live_sha256=digest(live), original_condition_hex=needle.hex(),
                            state_sha256=digest(state_path.read_bytes()),
                            original_and_live_condition_identical=True,
                            exact_condition_occurrences_original=1,
                            observed_loop_variable=variable,
                            nodes=[previous, current, reset, defeat]))
    executable = ROOT / 'upload/StarCraft(1).exe'
    executable_sha256 = digest(executable.read_bytes())
    assert executable_sha256 == 'ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
    god4 = ROOT / 'work/maps97/God Tower Defense.scx'
    result = dict(scope='Static original CHK and existing native diagnostic dumps only; no native or uploaded EXE execution.',
                  executable_sha256=executable_sha256,
                  god4=dict(source=str(god4.relative_to(ROOT)), source_sha256=digest(god4.read_bytes()),
                            dump='work/maps97/third97/map0-probe-state.txt',
                            dump_sha256=digest((ROOT / 'work/maps97/third97/map0-probe-state.txt').read_bytes()),
                            unsupported_read='0x006D0F78', field='GameData.host_name[25]',
                            primary_source='https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/game.h',
                            remaining_work='Canonical shared host identity, including host-slot changes and resume, must be carried through initialization/save/replay. Room title and viewer-local name are not substitutes.'),
                  classification='Unresolved literal-zero startup condition. These bytes were not newly derived or corrupted in the observed run. An intentional guard, compiler placeholder, or missing indirect patch has not been distinguished.',
                  retail_getter='Pinned 1.16.1 Deaths getter 00460380 dispatches this group and unit to00460446;0046044C dereferences58A364+4*player+48*unit, which wraps to zero. No valid canonical zero-address object established.',
                  forbidden_shortcut='Do not synthesize address-zero memory or bypass the authored Defeat branch.',
                  cases=results)
    output = args.output.resolve()
    output.parent.mkdir(parents=True,exist_ok=True)
    result['analysisVerified']=True
    result['mapCompatibilityPassed']=False
    result['analysisScriptSha256']=digest(Path(__file__).read_bytes())
    output.write_text(json.dumps(result, indent=2, ensure_ascii=False) + '\n')
    print(json.dumps(dict(result='PASS', cases=len(results), receipt=str(output))))


if __name__ == '__main__':
    main()
