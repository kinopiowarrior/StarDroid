#!/usr/bin/env python3
"""Verify pinned 1.16.1 interpreter witnesses without executing the PE."""
from pathlib import Path
import argparse
import hashlib
import json
import struct

REFERENCE_SHA = 'ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
WITNESSES = [
    (0x4d74cc, '8a410784c0740bfec8884107', 'Countdown is an unsigned byte and decrements only while nonzero.'),
    (0x4d8320, '8a0f8b450847fec9884807', 'wait consumes one byte, subtracts one modulo 256, and stores one byte.'),
    (0x4d7621, '02d3feca', 'waitrand adds its lower bound and subtracts one in the byte register.'),
    (0x4d762d, '885007', 'waitrand writes the byte countdown.'),
    (0x4d7500, '0fb6074783f844', 'Raw opcode byte and 69-entry dispatch range.'),
    (0x4d750c, 'ff24855c834d00', 'Opcode dispatch table is 4D835C.'),
    (0x4d8370, '20834d00ee754d00', 'Opcode 5 dispatches wait, opcode 6 dispatches waitrand.'),
    (0x4d6640, 'a100126d00568b3003f0', 'Index begins at the DWORD offset relative to the current script allocation.'),
    (0x4d6676, '668b460266894310', 'Set-script stores the selected header WORD in the image.'),
    (0x4d84c5, '0fb77110', 'Animation selection reads the existing image header WORD.'),
    (0x4d84cd, '8b3d00126d00', 'Animation selection reads the current shared script allocation pointer.'),
    (0x4d84d6, '0fb6c06a0003f7668b444608', 'Animation selection directly reads header+8+2*animation; no signature/count check in this consumer.'),
    (0x4d84e5, '66894112c641170066c741140000', 'New animation stores its WORD cursor and clears wait and return address.'),
    (0x4d82d5, '0fb7c02bf903c166897a04', 'call stores the post-operand relative WORD return cursor.'),
    (0x4d82ea, '8b4d080fb74104030500126d00', 'return loads the saved WORD offset relative to the current script allocation.'),
    (0x4d838c, '00754d00', 'Reserved opcode0C dispatches directly to the next-opcode fetch loop.'),
    (0x4d8454, '00754d00', 'Reserved opcode3E dispatches directly to the next-opcode fetch loop.'),
    (0x4d8468, '00754d00', 'Reserved opcode43 dispatches directly to the next-opcode fetch loop.'),
    (0x4d8390, '6b774d00b1774d00', 'Image LO over/underlay dispatches to handlers4D776B/4D77B1.'),
    (0x4d839c, 'de794d00127a4d00', 'High/low sprite opcodes dispatch to4D79DE/4D7A12.'),
    (0x4d77c9, '0fbe7fff8b55f48d45d0e898dfffff', 'Image LO underlay sign-extends the offset index before native LO lookup.'),
    (0x4d77d8, '8a45d433c98a4a0f02c86a0033c08a420e510245d00fb7cb5051', 'Image LO underlay adds both parent-image offsets in BYTE registers and selects below.'),
    (0x4d7792, '8a4ddc33c08a420f02c16a0133c98a4a0e50024dd80fb7c35150', 'Image LO overlay adds parent-image offsets in BYTE registers and selects above.'),
    (0x4d5798, 'f6c3020fbe317402f7de0fbe4901', 'Native LO lookup sign-extends coordinates and negates x for a flipped image.'),
    (0x4d79f3, '8b563c0fb6520d4a520fbe57ff0fbec95251508bc6', 'High sprite opcode uses parent elevation minus1 and signed coordinate bytes.'),
    (0x4d7a27, '6a01ebd1', 'Low sprite opcode fixes elevation1 and shares signed-coordinate decoding.'),
    (0x4d7a75, '0fbed20fbec9', 'spruluselo uses signed y/x coordinate operands.'),
    (0x4d7ad3, '8a400dfec80fb6c0500fbec30fbed2', 'sprul subtracts one BYTE elevation and sign-extends y/x coordinate operands.'),
    (0x4d7856, '0fbe55ff41510fbe4dfe', 'grdsprol sign-extends both coordinate operands before sprite creation.'),
    (0x4d715c, '8b560c8a451488420d', 'Common sprite factory stores the elevation as a BYTE.'),
    (0x4d76b0, '8a4fff33d28a560e02cb02d0', 'imgulnextid adds both relative coordinates with BYTE wrap.'),
    (0x4d7da6, 'c6052029650000', 'Opcode2D has a real cursor-state effect; it is intentionally not treated as a reserved no-op.'),
    (0x4d7943, '0fb7c35032c0e812ebfbff', 'uflunstable invokes the standalone flingy allocator; a static sprite or unit alias is not equivalent.'),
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
                  limitation='Exact instruction witnesses establish these consumer semantics; they are not a retail gameplay run or proof of complete interpreter equivalence.')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps(dict(passed=report['passed'], witnesses=len(rows), output=str(args.output))))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
