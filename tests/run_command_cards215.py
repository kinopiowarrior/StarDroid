#!/usr/bin/env python3
"""Compare every Android HUD slot in live engine captures with original PC BUTTONSET records.

The native cases write captures into a fresh directory using STARDROID_CARD_DUMP.
Repeat --cards for each scenario suite. --stat-tbl optionally names the original
English rez/stat_txt.tbl for readable original button labels and hotkeys.
"""
import argparse
import bisect
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from run_lobby_ui94 import extract_method

ROOT = Path(__file__).resolve().parents[1]
JAVA = ROOT / 'app/src/main/java/org/openbw/androidtest'
TESTS = ROOT / 'tests'
PC_HASH = 'f6c8b46d5ad6a0bb97b8331c2649b627c855ae6a09adc0b0d297ed57741c406b'
HUD_METHODS = ('commandBindings', 'currentCommands', 'commandHitForSlot', 'drawCommandFace', 'number', 'map')


def sha(data):
    return hashlib.sha256(data).hexdigest()


def read_stock():
    source = (ROOT / 'native-engine/web/eud_stock_buttons96.h').read_text()
    words = source.split('words[]={', 1)[1].split('};', 1)[0]
    raw = b''.join(struct.pack('<I', int(n, 16)) for n in re.findall(r'0x([0-9a-f]+)u', words))
    if sha(raw) != PC_HASH:
        raise ValueError('Original 1.16.1 command table hash mismatch')
    sets = {}
    for unit in range(250):
        count, address, _ = struct.unpack_from('<III', raw, 0x5187e8 - 0x515be8 + unit * 12)
        records = []
        for row in range(count):
            fields = struct.unpack_from('<HHIIHHHH', raw, address - 0x515be8 + row * 20)
            records.append((fields[0], fields[1], fields[6]))
        sets[unit] = records
    return sets


def labels_from_tbl(path):
    if path is None:
        return {}
    data = path.read_bytes()
    count, = struct.unpack_from('<H', data)
    offsets = struct.unpack_from('<' + 'H' * count, data, 2)
    bounds = sorted(set(offsets) | {len(data)})
    labels = {}
    for index, start in enumerate(offsets, 1):
        following = bounds[bisect.bisect_right(bounds, start)]
        # Button strings store a hotkey + display format byte followed by colored text.
        value = data[start:following].rstrip(b'\0')
        if len(value) > 2 and value[1] < 32:
            title = ''.join(chr(b) for b in value[2:] if b >= 32 or b == 10)
            labels[index] = {'label': title.split('\n', 1)[0], 'hotkey': chr(value[0])}
    return labels


def expected_slots(path, stock, labels):
    line = path.read_bytes().partition(b'\n')[0].decode('ascii')
    unit, cursor, retail_set, allowed, disabled = line.split('\t')
    retail_set = int(retail_set)
    if retail_set != -1 and retail_set not in stock:
        raise ValueError(f'{path.name}: invalid original button set {retail_set}')
    slots = [None] * 9
    for text, enabled in ((allowed, True), (disabled, False)):
        for icon in map(int, text.split()):
            choices = [(pos, label) for pos, graphic, label in stock.get(retail_set, ()) if graphic == icon]
            positions = {pos for pos, _ in choices}
            if len(positions) != 1 or not 1 <= next(iter(positions)) <= 9:
                raise ValueError(f'{path.name}: expected icon {icon} has no unique original position in set {retail_set}')
            position = positions.pop()
            if slots[position - 1] is not None:
                raise ValueError(f'{path.name}: two expected commands occupy slot {position}')
            refs = sorted({label for _, label in choices})
            slots[position - 1] = dict(icon=icon, enabled=enabled, labelIds=refs)
            if labels:
                slots[position - 1]['originalLabels'] = [labels[i] for i in refs if i in labels]
    return int(unit), int(cursor), retail_set, slots


def production_methods():
    source = (JAVA / 'NativeHud.java').read_text()
    result = []
    for name in HUD_METHODS:
        pattern = r'^  (?:(?:private|public|protected|static|final) )*[\w<>\[\],]+ ' + name + r'\('
        matches = list(re.finditer(pattern, source, re.MULTILINE))
        if len(matches) != 1:
            raise ValueError(f'Expected exactly one NativeHud.{name} definition')
        result.append(extract_method(source, matches[0]))
    return '\n'.join(result)


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cards', action='append', required=True, type=Path)
    parser.add_argument('--report', required=True, type=Path)
    parser.add_argument('--stat-tbl', type=Path)
    parser.add_argument('--java-home', type=Path, default=ROOT / '.tools/jdk-17.0.21+9')
    parser.add_argument('--json-jar', type=Path, default=ROOT / 'build-native/test-deps/json.jar')
    return parser.parse_args()


def main():
    args = parse_args()
    paths = []
    for directory in args.cards:
        found = sorted(directory.glob('*.tsv'))
        if not found:
            raise ValueError(f'Empty card capture directory: {directory}')
        paths.extend(found)
    if len(set(p.stem for p in paths)) != len(paths):
        raise ValueError('Duplicate capture case names')
    stock, labels = read_stock(), labels_from_tbl(args.stat_tbl)
    native = {p.stem: expected_slots(p, stock, labels) for p in paths}
    template = TESTS / 'CardSlotProbe215.java.in'
    inputs = [JAVA / 'NativeHud.java', JAVA / 'HudCache165.java', JAVA / 'CommandSlots.java',
              ROOT / 'app/src/main/assets/native/commands.json', template, Path(__file__).resolve()]
    with tempfile.TemporaryDirectory() as tmp:
        generated = Path(tmp) / 'CardSlotProbe215.java'
        generated.write_text(template.read_text().replace('@HUD_METHODS@', production_methods()))
        subprocess.run([args.java_home/'bin/javac', '-cp', args.json_jar, '-d', tmp,
                        generated, inputs[1], inputs[2]], check=True)
        result = subprocess.check_output([args.java_home/'bin/java', '-cp', tmp + os.pathsep + str(args.json_jar),
                                         'org.openbw.androidtest.CardSlotProbe215', inputs[3], *paths], text=True)
    cases, errors = {}, []
    for line in result.splitlines():
        record = json.loads(line)
        name, actual = record['case'], record['slots']
        unit, cursor, retail_set, expected = native[name]
        if len(actual) != 9:
            raise ValueError(f'{name}: malformed Android result')
        rows = []
        for slot, (want, got) in enumerate(zip(expected, actual), 1):
            passed = want is None and got is None
            if want is not None and got is not None:
                hotkeys = {ref['hotkey'] for ref in want.get('originalLabels', ())}
                passed = (got['icon'] == want['icon'] and got['enabled'] == want['enabled'] and
                          got['ramp'] in ((0, 2) if want['enabled'] else (1,)) and
                          (not hotkeys or got['hotkey'] in hotkeys))
            if not passed:
                errors.append({'case': name, 'slot': slot, 'expected': want, 'actual': got})
            rows.append({'slot': slot, 'expected': want, 'actual': got, 'passed': passed})
        cases[name] = dict(unit=unit, cursor=cursor, retailSet=retail_set, slots=rows)
    if set(cases) != set(native):
        raise ValueError('Missing a command-card result')
    report = dict(passed=not errors, cases=len(cases), slots=len(cases)*9, failures=errors,
                  scope='Real native output through Android command binding and drawCommandFace. '
                        'The host records the icon and tint-ramp argument passed to the bitmap renderer.',
                  pcButtonTableSha256=PC_HASH, androidInputs={str(p.relative_to(ROOT)):sha(p.read_bytes()) for p in inputs},
                  captures={p.stem:sha(p.read_bytes()) for p in paths}, matrix=cases)
    if args.stat_tbl:
        report['originalTextSha256'] = sha(args.stat_tbl.read_bytes())
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2, ensure_ascii=True) + '\n')
    print(f'{len(cases)} cases, {len(cases)*9} slots, {len(errors)} mismatches')
    for error in errors:
        print(json.dumps(error))
    return int(bool(errors))


if __name__ == '__main__':
    raise SystemExit(main())
