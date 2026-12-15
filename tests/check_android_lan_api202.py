#!/usr/bin/env python3
"""Check the shipped DEX map method references used by LAN teardown on Android 8 and 9."""
import argparse
import re
import struct
import zipfile
from pathlib import Path


def map_references(dex):
    def uint32(offset):
        return struct.unpack_from('<I', dex, offset)[0]

    def string_at(offset):
        # A DEX string starts with its UTF-16 length encoded as an unsigned LEB128.
        while dex[offset] & 128:
            offset += 1
        start = offset + 1
        return dex[start:dex.index(b'\0', start)].decode('ascii', 'replace')

    strings = [string_at(uint32(offset)) for offset in range(
        uint32(60), uint32(60) + 4 * uint32(56), 4)]
    types = [strings[uint32(offset)] for offset in range(
        uint32(68), uint32(68) + 4 * uint32(64), 4)]
    for offset in range(uint32(92), uint32(92) + 8 * uint32(88), 8):
        owner_id, prototype_id, name_id = struct.unpack_from('<HHI', dex, offset)
        owner = types[owner_id]
        if owner not in ('Ljava/util/Map;', 'Ljava/util/concurrent/ConcurrentHashMap;'):
            continue
        name = strings[name_id]
        if name not in ('keySet', 'entrySet', 'values', 'newKeySet'):
            continue
        prototype = uint32(76) + 12 * prototype_id
        ret = types[uint32(prototype + 4)]
        args = uint32(prototype + 8)
        parameters = '' if args == 0 else ''.join(
            types[struct.unpack_from('<H', dex, args + 4 + 2 * i)[0]] for i in range(uint32(args)))
        yield f'{owner}->{name}({parameters}){ret}'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('apk', type=Path)
    args = parser.parse_args()
    with zipfile.ZipFile(args.apk) as archive:
        names = [n for n in archive.namelist() if re.fullmatch(r'classes(?:[0-9]+)?\.dex', n)]
        references = sorted({ref for n in names for ref in map_references(archive.read(n))})
    for ref in references:
        print(ref)
    expected = 'Ljava/util/Map;->keySet()Ljava/util/Set;'
    if expected not in references or any('ConcurrentHashMap$KeySetView;' in ref for ref in references):
        raise SystemExit('FAIL Android 8/9 LAN teardown method descriptors')
    print('PASS Android 8/9 LAN map view method descriptors')


if __name__ == '__main__':
    main()
