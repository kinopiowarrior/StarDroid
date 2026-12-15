#!/usr/bin/env python3
"""Independent native single-unit and existing-sector MPQ read audit.

Uses synthetic plaintext and Python zlib/MPQ cipher fixtures. No game data.
Runs the actual production native reader, including chunked and full reads.
"""
from pathlib import Path
import hashlib, json, re, struct, subprocess, sys, tempfile, zlib
from create_mpq_zlib100 import archive as sectors, implode_literals
from create_mpq_empty102 import sparse_archive
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from rebuild_mission_mpq import cipher, hash_name

NAME = 'staredit/scenario.chk'
def sha(path): return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def encrypt(data, key):
    words = len(data) & ~3
    return cipher(data[:words], key, True) + data[words:]

def single(data, mode='raw', encrypted=False, fix=False, pad=False, prefix=0,
           bad=None, marked=True, checksum=False, wire_override=None):
    flags = 0x80000000 | (0x01000000 if marked else 0)
    if mode == 'zlib': wire, flags = b'\x02' + zlib.compress(data, 9), flags | 0x200
    elif mode == 'pkware': wire, flags = implode_literals(data), flags | 0x100
    elif mode == 'mixed': wire, flags = b'\x0a' + implode_literals(zlib.compress(data, 9)), flags | 0x200
    elif mode == 'stored': wire, flags = data, flags | 0x200
    else: wire = data
    if wire_override is not None: wire, flags = wire_override, flags | 0x200
    if checksum: flags |= 0x04000000
    if bad == 'mask': wire = b'\x20' + wire[1:]
    if bad == 'truncated-zlib': wire = wire[:-2]
    if bad == 'wrong-output': wire = b'\x02' + zlib.compress(data[:-1], 9)
    if bad == 'trailing-zlib': wire += b'not-padding'
    if bad == 'empty': wire = b''
    if pad:
        wire += bytes(-len(wire) % 4)
        if bad == 'padding': wire = wire[:-1] + b'\x01'
    offset = 176
    if encrypted:
        flags |= 0x10000
        key = hash_name('scenario.chk', 3)
        if fix: flags |= 0x20000; key = ((key + offset) ^ len(data)) & 0xffffffff
        wire = encrypt(wire, key)
    hashes = bytearray(b'\xff' * 128)
    struct.pack_into('<IIHHI', hashes, (hash_name(NAME, 0) & 7) * 16,
                     hash_name(NAME, 1), hash_name(NAME, 2), 0, 0, 0)
    stored = len(wire) + (1 if bad == 'outside' else 0)
    block = struct.pack('<IIII', offset, stored, len(data), flags)
    header = struct.pack('<4sIIHHIIII', b'MPQ\x1a', 32, offset + len(wire), 0, 3, 32, 160, 8, 1)
    return bytes(prefix) + header + cipher(hashes, hash_name('(hash table)', 3), True) + cipher(block, hash_name('(block table)', 3), True) + wire

def main():
    out = ROOT / 'build-native/single-unit-audit146'; out.mkdir(parents=True, exist_ok=True)
    engine = ROOT / 'native-engine'; template = ROOT / 'tests/NativeSingleUnitAudit146.cpp'
    headers = set()
    def dependency(path):
        path = path.resolve()
        if path in headers: return
        headers.add(path)
        for name in re.findall(r'^#include "([^\"]+)"', path.read_text(), re.M): dependency(path.parent / name)
    dependency(engine / 'data_loading.h')
    tracked = sorted(headers) + [Path(__file__), template,
        ROOT / 'tests/create_mpq_zlib100.py', ROOT / 'tests/create_mpq_empty102.py',
        ROOT / 'tests/create_eud_save95.py', ROOT / 'tests/create_ums_fixtures89.py',
        ROOT / 'scripts/rebuild_mission_mpq.py', ROOT / 'patches/native-mpq-single-unit146.patch',
        ROOT / 'scripts/prepare_native.py', ROOT / 'validation/source-reproduction145.json']
    before = {str(p.relative_to(ROOT)): sha(p) for p in tracked}
    binary = out / 'audit'; command = ['g++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-I' + str(engine), str(template), '-o', str(binary)]
    compiled = subprocess.run(command, capture_output=True, text=True)
    (out / 'compile.log').write_text(compiled.stdout + compiled.stderr); compiled.check_returncode()
    import os
    env = dict(os.environ, ASAN_OPTIONS='detect_leaks=0:abort_on_error=1', UBSAN_OPTIONS='halt_on_error=1')
    rows = []
    def run(label, data, expected, valid=True, exe=binary):
        archive = out / 'fixture.mpq'; reference = out / 'expected.bin'
        archive.write_bytes(data); reference.write_bytes(expected)
        call = subprocess.run([str(exe), str(archive), str(reference), label], capture_output=True, text=True, env=env, timeout=10)
        output = call.stdout + call.stderr
        passed = (call.returncode == 0) if valid else (call.returncode == 1 and 'Sanitizer' not in output and 'runtime error:' not in output)
        rows.append({'case': label, 'expected': 'accept' if valid else 'reject', 'passed': passed, 'fixtureSha256': hashlib.sha256(data).hexdigest()})
        if not passed:
            print(label, output); raise AssertionError(label)
    for size in (0, 1, 2, 3, 4, 61, 4093, 4094, 4095, 4096, 4097, 65535, 65536, 70003):
        data = bytes((i * 29 + 13) % 251 for i in range(size))
        for mode in ('raw', 'stored'):
            for encrypted, fix, pad in ((False, False, False), (True, False, False), (True, True, False), (True, True, True)):
                run(f'{mode}-{size}-cipher{encrypted}-fix{fix}-pad{pad}', single(data, mode, encrypted, fix, pad), data)
    for size in (128, 4095, 4096, 4097, 70003):
        data = (b'Native single-unit campaign and music decoding.\0' * (size // 46 + 1))[:size]
        for mode in ('zlib', 'mixed', 'pkware'):
            for encrypted, fix, pad in ((False, False, False), (True, False, False), (True, True, False), (True, True, True)):
                run(f'{mode}-{size}-cipher{encrypted}-fix{fix}-pad{pad}', single(data, mode, encrypted, fix, pad), data)
    data = b'StarDroid' * 1100
    for prefix in (512, 1024):
        run('prefixed-fixed-key-' + str(prefix), single(data, 'zlib', True, True, prefix=prefix), data)
    run('single-unit-ignores-sector-checksum-flag', single(data, 'zlib', checksum=True), data)
    for bad in ('outside', 'empty', 'mask', 'truncated-zlib', 'wrong-output', 'trailing-zlib'):
        run('reject-' + bad, single(data, 'zlib', bad=bad), data, False)
    for size in (1, 2, 3, 4095, 70003):
        raw = bytes(i % 251 for i in range(size))
        run('reject-raw-padding-' + str(size), single(raw, 'raw', True, True, True, bad='padding'), raw, False)
    # A real DCL match stream can compress16 repeated bytes to15, then cipher
    # padding makes the stored size equal the raw size. Keep the legacy exact
    # PKWARE probe working for this whole-file case without misreading raw data.
    bits = []
    def put(value, count): bits.extend((value >> i) & 1 for i in range(count))
    for _ in range(2): put(0, 1); put(65, 8)
    for _ in range(7): put(1, 1); put(1, 2); put(1, 1); put(3, 2); put(0, 2)
    put(1, 1); put(0, 2); put(0, 2); put(56, 6); put(31, 5)
    tight = b'\x08\x00\x06' + bytes(sum(bits[i+j] << j for j in range(min(8, len(bits)-i))) for i in range(0, len(bits), 8))
    assert len(tight) == 15
    run('single-unit-exact-pkware-padding', single(b'A' * 16, encrypted=True, fix=True, pad=True, wire_override=tight), b'A' * 16)
    raw = b'\x08\x00\x06plain content'
    run('single-unit-raw-pkware-lookalike', single(raw, 'stored', True, True), raw)
    # Sector-based data is unchanged, including encrypted/CRC/mixed codecs and
    # protected compressed-size fields. These fixtures use a separate writer.
    for mixed in (False, True):
        for encrypted in (False, True):
            for crc in (False, True):
                run(f'existing-sectors-{mixed}-{encrypted}-{crc}', sectors(data, mixed, encrypted, crc), data)
    sparse = b'A' * 512 + bytes(1024) + b'B' * 512
    for encrypted in (False, True):
        run('existing-sparse-protected-' + str(encrypted), sparse_archive(sparse, encrypted=encrypted, crc=True, fix_key=encrypted, protected_size=True), sparse)
    # Confirm the original released reader really rejects this supported input.
    base = out / 'baseline'; base.mkdir(exist_ok=True)
    (base / 'data_loading.h').write_bytes((engine / 'data_loading.h').read_bytes())
    subprocess.run(['patch', '--batch', '-R', '-p1', '-i', str(ROOT / 'patches/native-mpq-single-unit146.patch')], cwd=base, check=True, capture_output=True)
    expected_hash = json.loads((ROOT / 'validation/source-reproduction145.json').read_text())['preparedEngineSources']['data_loading.h']
    assert sha(base / 'data_loading.h') == expected_hash
    oldbin = out / 'baseline-audit'
    subprocess.run(['g++', '-std=c++17', '-O1', '-I' + str(base), '-I' + str(engine), str(template), '-o', str(oldbin)], check=True)
    run('released-baseline-rejects-single-unit-zlib', single(data, 'zlib'), data, False, oldbin)
    stable = before == {str(p.relative_to(ROOT)): sha(p) for p in tracked}
    assert stable
    report = {'passed': True, 'build': 146, 'checks': len(rows), 'results': rows, 'sourceSha256': before,
        'binarySha256': sha(binary), 'baselineReaderSha256': expected_hash, 'sourcesUnchangedDuringRun': stable,
        'sanitizers': ['address', 'undefined'], 'leakSanitizer': False, 'physicalAndroid': False,
        'scope': __doc__, 'limitation': 'Synthetic independent archive fixtures; actual campaign/music integration is covered separately.'}
    (ROOT / 'validation/single-unit-audit146.json').write_text(json.dumps(report, indent=2) + '\n')
    print('PASS', len(rows), 'native reader cases; exact released baseline fails the regression fixture')
if __name__ == '__main__': main()
