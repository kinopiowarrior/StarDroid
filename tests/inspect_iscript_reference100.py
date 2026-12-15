#!/usr/bin/env python3
"""Verify pinned 1.16.1 standalone-flingy/cursor witnesses without executing the PE."""
from pathlib import Path
import argparse
import hashlib
import json
import struct

REFERENCE_SHA = 'ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
from inspect_iscript_reference99 import WITNESSES as RETAINED99
WITNESSES = list(RETAINED99) + [
 (0x49641c, 'c7460801000000', 'Standalone initialization stores raw DWORD 1 at HP+8 (one 256th of a unit hit point).'),
 (0x496530, 'bae0fe630033c0b9130000008bfaf3ab89153cff6300891538ff6300a3c8fe6300a334ff6300', 'Initialization zeroes exactly nineteen DWORDs (one 0x4C-byte slot) at 0x63FEE0; free head/tail point there and active head/tail are null.'),
 (0x496464, '8b3538ff630085f60f849e0000006a00508b450856e8e2feffff85c00f848a000000', 'Allocation checks the standalone free list before initializing the requested type; an exhausted pool returns without initialization/RNG.'),
 (0x4d7915, '8b450c668b1f83c70285c00f85dafbffff8b463c668b48160fbe560f668b40140fbfc903d10fbe4e0e0fbfc003c80fb7c35032c0e812ebfbff', 'uflunstable consumes a WORD, suppresses effects in prediction, adds signed image offsets to sprite position, and creates with owner 0.'),
 (0x4d794e, '85c00f84a1fbffffe895dcfbff8bf0e88efffaff', 'Only successful allocation calls random-target initialization and the native creation visibility update.'),
 (0x495600, '8b0d18c651008b3d18ca510041890d18c651008b0d14ca510069c9354e5a014741890d14ca5100c1e910893d18ca510081e1ff7f0000', 'Random initialization consumes LCG source 2 (0x51C610 + 8) once, using the shared 22695477 multiplier and 15-bit result.'),
 (0x495636, '8b780c0fb6d18848238848210fbf7714c1e2038b8a282d5100c1e108c1f90803ce8bb22c2d51000fbf5716c1e608c1fe0803f2', 'Low random BYTE sets heading/next direction, and raw direction-table components become integer pixel offsets (radius 256).'),
 (0x496373, 'c6462000c7463c000000008b0c85f89e6c00894e34668b0c45789c6c008a5d1066894e488a88209e6c00884e228a8858986c00884e27', 'Initialization writes movement flags, next speed and type movement parameters; current speed/velocity/current and desired velocity directions are not cleared here.'),
 (0x4961f0, '568b770c85f67416e8231700008b470c8b481c85c97507c7470c000000008b470c85c00f8580000000', 'Per-frame lifecycle executes existing sprite images first; the slot is returned to its free list only once no sprite remains.'),
 (0x496299, '8a57208bf78815c2fe6300e897f5ffffe802faffff8bc7e8cbedffffe806f4ffff8a47208a0dc2fe630057a2c0fe6300884f20e85ffdffff', 'Standalone movement uses the native heading/speed/flags/position pipeline and movement-animation transition, without unit pathfinding or projectile lifetime.'),
 (0x4962d1, '8b470c0fbf50140fb70d508462003bd173230fbf50160fb70db48462003bd17314668b5710663b57287524668b4f12663b4f2a751a8b701c85f674138d49006a018bcee8572104008b760485f675f0', 'Unsigned bounds test includes negative off-map positions; reaching target or leaving map runs Death (animation 1) for every image.'),
 (0x4d9505, 'e8f63a0100e8c12efbffe81ccefbffe8f7effaff', 'Frame processing orders units, bullets, standalone flingies, then thingies.'),
 (0x4d7d9b, '8b450c85c00f855af7ffffc6052029650000e94ef7ffff', 'Opcode 2D suppresses effects for prediction and otherwise clears the local cursor-animation-active BYTE.'),
 (0x488180, 'a02029650084c07452', 'Cursor animation update is gated by that exact active BYTE.'),
 (0x4886ca, 'c6052029650001', 'Starting the order marker sets the same cursor active BYTE.'),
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
    report = dict(build=100, passed=all(row['passed'] for row in rows),
                  staticOnly=True, referenceSha256=digest,
                  inspectorSha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
                  sourceSha256={str(path.relative_to(Path(__file__).resolve().parents[1])):hashlib.sha256(path.read_bytes()).hexdigest() for path in (Path(__file__).resolve(),Path(__file__).resolve().with_name('inspect_iscript_reference99.py'))},
                  witnesses=rows,
                  limitation='Exact instruction witnesses establish these consumer semantics; they are not a retail gameplay run or proof of complete interpreter equivalence.')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps(dict(passed=report['passed'], witnesses=len(rows), output=str(args.output))))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
