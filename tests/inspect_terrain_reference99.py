#!/usr/bin/env python3
"""Verify pinned 1.16.1 terrain ABI witnesses without executing the PE."""
from pathlib import Path
import argparse
import hashlib
import json
import struct

REFERENCE_SHA = 'ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
WITNESSES = [
    (0x4bd826, 'a3d0935900', 'Original VF4 allocation is stored at0x5993D0.'),
    (0x4bd82e, 'c1e805', 'VF4 entry count is file bytes divided by32.'),
    (0x4bd15e, 'a1d0935900', 'Ground height reads the live VF4 allocation.'),
    (0x4bd169, '0fb70450a804', 'Height reads a16-bit minitile attribute and tests high bit4.'),
    (0x4bd17a, '0fb6c0d1e883e001', 'Medium height is VF4 attribute bit2.'),
    (0x42d586, '8b1560126d00', 'Walkability reads packed map tile state at0x6D1260.'),
    (0x42d591, '8b1482f7c200004000', 'Tile records are4 bytes; creep flag is packed bit22.'),
    (0x42d59c, 'f7c200000020', 'Partial-cell walkability selects packed bit29.'),
    (0x42d5a4, '8b1594846200', 'Partial-cell lookup reads cached megatiles at0x628494.'),
    (0x42d5ac, '668b3c42', 'Cached megatiles are16-bit words.'),
    (0x42d5be, '81e7ff7f0000', 'Walkability masks cached megatile index to low15 bits.'),
    (0x42d5d8, 'a1d0935900f6045001', 'Partial-cell lookup consumes live VF4 walkability bit1.'),
    (0x42d5ea, 'f7c200000100', 'Nonpartial walkability consumes packed tile bit16.'),
    (0x4a41bd, 'a194846200', 'Minimap reads the cached megatile allocation.'),
    (0x4a41fe, '81e2ff7f0000', 'Minimap also masks cached megatile index to15 bits.'),
    (0x4a4214, '0fb6541a37', 'Minimap samples VR4 palette byte55.'),
    (0x4bcefd, '66890a66c746020000', 'Cache initialization stores the megatile WORD and clears the upper tile-state WORD.'),
    (0x4bcf1b, 'c1e010', 'CV5 terrain flags occupy the upper16 tile-state bits.'),
    (0x4bcf3d, '83c20283c604', 'Independent megatile and tile-state arrays advance2 and4 bytes.'),
    (0x483266, '8b0d94846200a160126d00', 'Separate path graph construction consumes cached megatiles and tile flags.'),
    (0x483272, '8b35fc5b6d00', 'Path graph remains a separate allocation at0x6D5BFC.'),
    (0x4832e2, '8b0dd0935900', 'Explicit path graph construction consumes VF4; raw VF4 writes do not call this routine.'),
]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    raw = args.reference.read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    if digest != REFERENCE_SHA:
        raise ValueError('Reference executable SHA256 differs from pinned 1.16.1 input')
    pe = struct.unpack_from('<I', raw, 0x3c)[0]
    if raw[pe:pe+4] != b'PE\0\0':
        raise ValueError('Invalid PE signature')
    section_count = struct.unpack_from('<H', raw, pe+6)[0]
    optional_size = struct.unpack_from('<H', raw, pe+20)[0]
    image_base = struct.unpack_from('<I', raw, pe+24+28)[0]
    sections = [struct.unpack_from('<IIII', raw, pe+24+optional_size+i*40+8)
                for i in range(section_count)]

    def read_virtual(address, count):
        rva = address-image_base
        for virtual_size, virtual_address, raw_size, raw_offset in sections:
            offset = rva-virtual_address
            if 0 <= offset and offset+count <= raw_size:
                return raw[raw_offset+offset:raw_offset+offset+count]
        raise ValueError(f'Unmapped witness address {address:#x}')

    rows = []
    for address, expected, meaning in WITNESSES:
        actual = read_virtual(address, len(bytes.fromhex(expected))).hex()
        rows.append(dict(address=hex(address), expected=expected, actual=actual,
                         passed=actual == expected, meaning=meaning))
    report = dict(build=99, passed=all(row['passed'] for row in rows),
                  staticOnly=True, referenceSha256=digest,
                  inspectorSha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
                  witnesses=rows,
                  limitation='Exact instruction witnesses establish these consumer semantics; they are not a retail gameplay run or proof of complete terrain/pathfinding equivalence.')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps(dict(passed=report['passed'], witnesses=len(rows), output=str(args.output))))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
