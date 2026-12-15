#!/usr/bin/env python3
"""Check classic string operand widths in a caller-owned reference executable.

This reads PE bytes only. It never executes or packages the original client.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path


def inspect(executable):
    reference = Path(__file__).with_name('eud_text106_reference.json')
    expected = json.loads(reference.read_text())
    data = executable.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if digest != expected['executableSha256']:
        raise ValueError('Reference executable differs')
    pe = struct.unpack_from('<I', data, 0x3c)[0]
    if data[:2] != b'MZ' or data[pe:pe + 4] != b'PE\0\0':
        raise ValueError('Expected a PE executable')
    count = struct.unpack_from('<H', data, pe + 6)[0]
    optional = struct.unpack_from('<H', data, pe + 20)[0]
    base = struct.unpack_from('<I', data, pe + 52)[0]

    def read(address, size):
        matches = []
        for i in range(count):
            at = pe + 24 + optional + i * 40
            _, rva, raw_size, raw_offset = struct.unpack_from('<IIII', data, at + 8)
            offset = address - base - rva
            if 0 <= offset and offset + size <= raw_size:
                matches.append(data[raw_offset + offset:raw_offset + offset + size])
        if len(matches) != 1:
            raise ValueError('Reference span is not uniquely file-backed')
        return matches[0]

    for span in expected['spans']:
        actual = read(int(span['address'], 16), span['size'])
        if hashlib.sha256(actual).hexdigest() != span['sha256']:
            raise ValueError('Reference span differs: ' + span['meaning'])
    return dict(testedBuild=106, passed=True, staticInspectionOnly=True,
                retailExecution=False, executableSha256=digest,
                spanCount=len(expected['spans']), spans=expected['spans'],
                scope=expected['scope'], sourceSha256={
                    'tests/' + p.name: hashlib.sha256(p.read_bytes()).hexdigest()
                    for p in (Path(__file__), reference)})


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', required=True, type=Path)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    result = inspect(args.exe)
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps({key: result[key] for key in (
        'testedBuild', 'passed', 'spanCount', 'staticInspectionOnly', 'retailExecution')}))
