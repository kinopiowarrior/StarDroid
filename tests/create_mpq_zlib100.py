#!/usr/bin/env python3
"""CC0 MPQ codec fixtures, including PKWARE(zlib(data)) mixed sectors."""
from pathlib import Path
import argparse, struct, zlib
from create_ums_fixtures89 import cipher, hash_name
from create_eud_save95 import make


def implode_literals(data):
    # PKWARE DCL binary literals with dictionary4; end-marker length519.
    bits = 0
    count = 0
    out = bytearray([0, 4])
    def put(value, width):
        nonlocal bits, count
        bits |= value << count
        count += width
        while count >= 8:
            out.append(bits & 255)
            bits >>= 8
            count -= 8
    for value in data:
        put(value << 1, 9)
    put(0xff01, 16)
    if count:
        out.append(bits & 255)
    return bytes(out)


def archive(data, mixed=False, encrypted=False, crc=False, sector=4096):
    name = 'staredit\\scenario.chk'
    key = hash_name('scenario.chk', 3)
    parts = []
    for index, at in enumerate(range(0, len(data), sector)):
        raw = data[at:at+sector]
        packed = zlib.compress(raw, 9)
        packed = (b'\x0a' + implode_literals(packed)) if mixed and index % 2 else (b'\x02' + packed)
        if len(packed) >= len(raw):
            packed = raw
        if encrypted:
            # Only complete DWORDs are encrypted; Storm preserves tail bytes.
            n = len(packed) & ~3
            packed = cipher(packed[:n], (key + index) & 0xffffffff, True) + packed[n:]
        parts.append(packed)
    offsets = [4 * (len(parts) + 1 + bool(crc))]
    for part in parts:
        offsets.append(offsets[-1] + len(part))
    checksums = bytes(4 * len(parts)) if crc else b''
    if crc:
        offsets.append(offsets[-1] + len(checksums))
    table = struct.pack('<' + 'I' * len(offsets), *offsets)
    if encrypted:
        table = cipher(table, (key - 1) & 0xffffffff, True)
    wire = table + b''.join(parts) + checksums
    flags = 0x80000200 | (0x10000 if encrypted else 0) | (0x4000000 if crc else 0)
    hashes = bytearray(b'\xff' * 128)
    struct.pack_into('<IIHHI', hashes, hash_name(name, 0) % 8 * 16,
                     hash_name(name, 1), hash_name(name, 2), 0, 0, 0)
    block = struct.pack('<4I', 176, len(wire), len(data), flags)
    shift = (sector // 512).bit_length() - 1
    return (struct.pack('<4sIIHHIIII', b'MPQ\x1a', 32, 176 + len(wire), 0, shift, 32, 160, 8, 1)
            + cipher(hashes, hash_name('(hash table)', 3), True)
            + cipher(block, hash_name('(block table)', 3), True) + wire)


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('output', type=Path)
    a = p.parse_args()
    a.output.parent.mkdir(parents=True, exist_ok=True)
    a.output.write_bytes(archive(make(), mixed=True, encrypted=True, crc=True))
    print(a.output)
