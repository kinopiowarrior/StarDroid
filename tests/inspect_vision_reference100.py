#!/usr/bin/env python3
"""Verify pinned 1.16.1 vision flag and sight-table boundary witnesses without executing the PE."""
from pathlib import Path
import argparse
import hashlib
import json
import struct

REFERENCE_SHA = 'ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
WITNESSES = [
    (0x4e5bfd, '0fb681383266005dc20400', 'Normal UnitSightRange returns the unsigned DAT byte directly; no clamp follows.'),
    (0x4e5fe8, 'e853fbffff8b8bdc0000000fbf5716c1e90283e101510fbf4f1452518bcee8e5a6f9ff', 'RevealSightArea passes the getter result unchanged to the vision consumer.'),
    (0x4806f7, '8bf181feff0000000f87da000000', 'The entry bounds check compares the player visibility mask in ECX, not the sight range in EAX.'),
    (0x480705, '6bc01c05183a5100', 'Vision indexes the sight table at 0x513A18 with raw range times 28.'),
    (0x48098a, 'b80c000000b9183a5100e8c7a3faff', 'Initialization builds exactly 12 sight entries from 0x513A18.'),
    (0x47f208, '0fb68402683b5100', 'The following allocation 0x513B68 is independently consumed as a byte lookup, not another sight record.'),
    (0x4807df, '5e8be55dc20c00', 'High unsigned visibility masks branch directly to the return, before reading any sight record.'),
    (0x4e5f38, '8a5f4c80fb08720e8a872101000084c00f84be000000', 'A neutral owner reveals only when the parasite byte is nonzero.'),
    (0x4e5f75, '80fb080fb697210100008bf2730a0fb6c30b3485ecf15700', 'Only owners0..7 contribute their own shared-vision DWORD; neutral owners skip it.'),
    (0x4e5f8d, 'b801000000b9f0f1570085d074030b71fcd1e085d074020b31d1e085d074030b7104d1e085d074030b7108d1e085d074030b710cd1e085d074030b711083c118d1e081f920f257007cc0', 'Parasite participant bits include each participants shared-vision DWORD.'),
    (0x45518e, '8b4d08b001d2e08a8e23010000536a000ac86a01bbfb030000888e23010000', 'Optical Flare ORs a source-player bit into the byte at CUnit+0x123; it is not a Boolean.'),
    (0x455288, 'c6832101000000c6832301000000', 'Restoration clears parasite and blindness bytes.'),
    (0x4e5b65, '8b450885c075138a822301000084c07409b8020000005dc20400', 'Unless explicitly ignored, any nonzero blindness mask produces sight radius2.'),
    (0x40346d, '8a882301000084c97506b801000000c333c0c3', 'Detector eligibility returns false for any nonzero blindness byte.'),
    (0x48b990, '8b75088a4e4c8b465cb201d2e2089021010000', 'Parasite ORs the source-player bit into CUnit+0x121.'),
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
    sight_rows = []
    for radius in range(12):
        values = struct.unpack('<7I', read_virtual(0x513a18 + radius * 28, 28))
        expected = (3 + radius * 2, 3 + radius * 2, 3, 3, 0, 0, 0)
        sight_rows.append(dict(radius=radius, initialFields=values, passed=values == expected))
    after_table = struct.unpack('<7I', read_virtual(0x513b68, 28))
    report = dict(build=100, passed=all(row['passed'] for row in rows + sight_rows),
                  staticOnly=True, referenceSha256=digest,
                  inspectorSha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
                  witnesses=rows, sightEntries=sight_rows, fieldsAtIndex12=after_table,
                  limitation='These are static 1.16.1 witnesses, not a retail gameplay run or a claim about the newer Remastered adapter for this field.')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps(dict(passed=report['passed'], witnesses=len(rows), output=str(args.output))))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
