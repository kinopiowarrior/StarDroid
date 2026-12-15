#!/usr/bin/env python3
"""Bounded production patch reader: original synthetic archives and caller MPQ.

No game data are embedded. Native header is exactly the one used by JNI.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from rebuild_mission_mpq import cipher, hash_name

NAMES = ['arr/' + n + '.dat' for n in ('units', 'weapons', 'flingy', 'sprites',
         'images', 'orders', 'techdata', 'upgrades', 'sfxdata', 'portdata', 'mapdata')]
NAMES += ['scripts/' + n + '.bin' for n in ('iscript', 'aiscript', 'bwscript')]
NAMES += ['rez/gluall.tbl', 'rez/gluall_mac.tbl', 'rez/titledlg.bin', 'rez/titledlg_mac.bin',
          'rez/spd_dlg.bin', 'rez/glubnres.res', 'rez/gluchat.bin', 'rez/minimappreview.bin',
          'rez/stat_txt.tbl', 'templates/templates.lst', 'templates/pgl(1).got',
          'glue/battle.net/icons/icons.pcx', 'game/tfontgam.pcx', 'rez/crdt_exp.txt', 'templates/kbk(1).got']

def canonical(members):
    out = bytearray(b'SDP119\0\1')
    for name in NAMES:
        out += struct.pack('<I', len(name)) + name.encode('ascii')
        if name not in members: out += struct.pack('<I', 0xffffffff)
        else: out += struct.pack('<I', len(members[name])) + members[name]
    return out

def encrypt(data, key):
    n = len(data) & ~3
    return cipher(data[:n], key, True) + data[n:]

def mpq(members, mode='raw', prefix=0, encrypted=False, overrides=None):
    count = 32
    table = bytearray(b'\xff' * (count * 16))
    data = bytearray()
    blocks = bytearray()
    for i, (name, raw) in enumerate(members.items()):
        flags = 0x80000000
        offset = 32 + len(data)
        key = ((hash_name(name.rsplit('/', 1)[-1], 3) + offset) ^ len(raw)) & 0xffffffff
        if mode == 'single':
            packed = b'\x02' + zlib.compress(raw)
            flags |= 0x01000200
            if encrypted: packed = encrypt(packed, key)
        elif mode == 'sector':
            sectors = []
            for at in range(0, len(raw), 4096):
                part = raw[at:at+4096]
                compressed = b'\x02' + zlib.compress(part)
                sectors.append(compressed if len(compressed) < len(part) else part)
            start = 4 * (len(sectors) + 1)
            offsets = [start]
            for sector in sectors: offsets.append(offsets[-1] + len(sector))
            packed = struct.pack('<' + 'I' * len(offsets), *offsets)
            if encrypted: packed = encrypt(packed, (key - 1) & 0xffffffff)
            for sn, sector in enumerate(sectors):
                packed += encrypt(sector, (key + sn) & 0xffffffff) if encrypted else sector
            flags |= 0x200
        else:
            packed = raw
            if encrypted:
                packed = b''.join(encrypt(raw[at:at+4096], (key + at//4096) & 0xffffffff)
                                  for at in range(0, len(raw), 4096))
        if encrypted: flags |= 0x30000
        block = [offset, len(packed), len(raw), flags]
        if overrides and name in overrides:
            for at, value in overrides[name].items(): block[at] = value
        blocks += struct.pack('<4I', *block)
        slot = hash_name(name, 0) % count
        while table[slot*16:slot*16+16] != b'\xff' * 16: slot = (slot + 1) % count
        struct.pack_into('<IIHHI', table, slot*16, hash_name(name, 1), hash_name(name, 2), 0, 0, i)
        data += packed
    ht = 32 + len(data)
    bt = ht + len(table)
    header = struct.pack('<4sIIHHIIII', b'MPQ\x1a', 32, bt+len(blocks), 0, 3, ht, bt, count, len(members))
    return b'P' * prefix + header + data + cipher(table, hash_name('(hash table)', 3), True) + cipher(blocks, hash_name('(block table)', 3), True)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--supplied', type=Path, required=True)
    args = p.parse_args()
    out = ROOT / 'build-native/patch119'; out.mkdir(parents=True, exist_ok=True)
    binary = out / 'native-patch-probe119'
    command = ['g++', '-std=c++17', '-O1', '-g0', '-I', str(ROOT/'native-engine'),
               str(ROOT/'tests/native_patch_probe119.cpp'), '-o', str(binary)]
    subprocess.run(command, check=True)
    rows = []
    def run(name, data, expected=None, valid=True):
        path = out / (name + '.mpq'); path.write_bytes(data)
        dest = out / (name + '.stream'); dest.unlink(missing_ok=True)
        r = subprocess.run([str(binary), str(path), str(dest)], capture_output=True, timeout=15)
        assert (r.returncode == 0) == valid, (name, r.stderr.decode())
        if expected is not None: assert dest.read_bytes() == expected, name
        rows.append({'name': name, 'passed': True, 'accepted': valid})
    members = {'arr/units.dat': bytes(range(64))*200,
               'scripts/aiscript.bin': b'Original test content.\0'*400}
    expected = canonical(members)
    for mode in ('raw', 'sector', 'single'):
        for encrypted in (False, True):
            name = mode + ('-encrypted' if encrypted else '')
            run(name, mpq(members, mode, encrypted=encrypted), expected)
    run('launcher-prefix', mpq(members, prefix=512), expected)
    subprocess.run([str(binary), '--check-header-cache', str(out/'launcher-prefix.mpq')], check=True, capture_output=True)
    rows.append({'name':'concurrent-prefix-header-mutation', 'passed':True, 'accepted':False})
    run('changed-member', mpq(dict(members, **{'arr/units.dat': b'changed'})), canonical(dict(members, **{'arr/units.dat': b'changed'})))
    run('empty-versus-missing', mpq({'arr/units.dat': b''}), canonical({'arr/units.dat': b''}))
    run('no-gameplay-members', mpq({'readme.txt': b'1.16.1'}), valid=False)
    run('member-too-large', mpq(members, overrides={'arr/units.dat': {2: 2*1024*1024+1}}), valid=False)
    run('packed-too-large', mpq(members, overrides={'arr/units.dat': {1: 4*1024*1024+1}}), valid=False)
    run('deleted-member', mpq(members, overrides={'arr/units.dat': {3: 0}}), valid=False)
    run('truncated', mpq(members)[:-1], valid=False)
    run('empty', b'', valid=False)
    run('random', b'not an archive' * 200, valid=False)
    broken = bytearray(mpq(members)); struct.pack_into('<I', broken, 24, 0x100000)
    run('oversized-table', broken, valid=False)
    broken = bytearray(mpq(members)); struct.pack_into('<H', broken, 14, 30)
    run('oversized-sectors', broken, valid=False)
    broken = bytearray(mpq(members)); struct.pack_into('<H', broken, 12, 2)
    run('unsupported-header', broken, valid=False)
    broken = bytearray(mpq(members, mode='sector')); struct.pack_into('<I', broken, 36, 100000000)
    run('corrupt-sector-offset', broken, valid=False)
    run('total-size-limit', mpq({n: b'A' * (2*1024*1024) for n in NAMES}, mode='single'), valid=False)
    supplied = out / 'supplied.stream'
    subprocess.run([str(binary), str(args.supplied), str(supplied)], check=True, capture_output=True)
    report = {'build':119, 'passed':True, 'cases':rows,
              'suppliedSha256':hashlib.sha256(args.supplied.read_bytes()).hexdigest(),
              'suppliedCanonicalSha256':hashlib.sha256(supplied.read_bytes()).hexdigest(),
              'sourceSha256':{str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest()
                for p in [ROOT/'native/patch_probe119.h', ROOT/'tests/native_patch_probe119.cpp', Path(__file__)]},
              'scope':'Production probe on synthetic packing, encryption, missing/empty and malformed cases, plus caller patch. No physical Android test.'}
    (ROOT/'validation/native-patch-probe119.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed': True, 'cases': len(rows), 'suppliedCanonicalSha256':report['suppliedCanonicalSha256']}))

if __name__ == '__main__': main()
