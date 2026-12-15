#!/usr/bin/env python3
"""Reconstruct29 patch probe members from an original Blizzard installer.

Reads bytes only; never runs the installer. Supply the compiled native MPQ
extractor/probe and caller-owned base MPQs. Outputs a PRIVATE probe-only MPQ,
its canonical stream and hash-only provenance JSON. Do not distribute fixtures.
"""
from pathlib import Path
import argparse, hashlib, json, struct, subprocess, sys, tempfile, zlib
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from bnupdate_delta119 import apply
from create_ums_fixtures89 import cipher, hash_name


def sha(data): return hashlib.sha256(data).hexdigest()


def fixture_mpq(target):
    entries = [(n, b) for n, b in target.items() if b is not None]
    slots = 128
    hashes = bytearray(b'\xff' * (slots * 16))
    blocks, body = bytearray(), bytearray()
    offset = 32 + len(hashes) + len(entries) * 16
    for index, (name, data) in enumerate(entries):
        name = name.replace('/', '\\')
        slot = hash_name(name, 0) % slots
        while hashes[slot*16:slot*16+16] != b'\xff'*16:
            slot = (slot + 1) % slots
        struct.pack_into('<IIHHI', hashes, slot*16, hash_name(name, 1), hash_name(name, 2), 0, 0, index)
        blocks += struct.pack('<4I', offset+len(body), len(data), len(data), 0x81000000)
        body += data
    return (struct.pack('<4sIIHHIIII', b'MPQ\x1a', 32, offset+len(body), 0, 3, 32,
                        32+len(hashes), slots, len(entries))
            + cipher(hashes, hash_name('(hash table)', 3), True)
            + cipher(blocks, hash_name('(block table)', 3), True) + body)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--installer', type=Path, required=True)
    p.add_argument('--version', required=True, help='Reviewed release declared by patch.cmd or patch.txt')
    p.add_argument('--product', choices=['StarCraft', 'Brood War'], required=True)
    p.add_argument('--source-url', required=True)
    p.add_argument('--base', type=Path, action='append', default=[])
    p.add_argument('--extractor', type=Path, required=True)
    p.add_argument('--probe', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    a = p.parse_args()
    a.extractor, a.probe = a.extractor.resolve(), a.probe.resolve()
    schema = json.loads((ROOT/'tests/patch-probe119-schema.json').read_text())
    names = schema['names']
    if a.installer.stat().st_size > 200*1024*1024: raise ValueError('Installer too large')
    installer = a.installer.read_bytes()
    offset = next((i for i in range(0, len(installer)-32, 512)
                   if installer[i:i+8] == b'MPQ\x1a \0\0\0'), None)
    if offset is None: raise ValueError('No aligned classic MPQ header')
    a.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as private:
        work = Path(private)
        payload = work/'payload.mpq'; payload.write_bytes(installer[offset:])
        def extract(archive, name):
            result = work/'member.bin'
            process = subprocess.run([str(a.extractor), str(archive), name, str(result)],
                                     capture_output=True, timeout=30)
            return result.read_bytes() if process.returncode == 0 else None
        listing = extract(payload, 'patch.lst')
        if listing is None: raise ValueError('Missing patch.lst')
        command, patchtext = extract(payload, 'patch.cmd'), extract(payload, 'patch.txt')
        mapping = {}
        for line in listing.decode(errors='replace').splitlines():
            fields = line.split(';')
            if len(fields) == 3 and int(fields[2], 0) == 0:
                mapping[fields[0].replace('\\', '/').lower()] = fields[1]
        members, evidence, target = [], [], {}
        for name in names:
            if name not in mapping:
                target[name] = None
                members.append(dict(name=name, size=None, sha256=None, evidence='absent from neutral patch.lst'))
                continue
            record = extract(payload, mapping[name])
            if record is None or len(record) < 24: raise ValueError('Missing/bad patch record: '+name)
            crc, old, new = struct.unpack_from('<III', record, 4)
            base, base_name = (b'', None) if old == 0 and crc == 0 else (None, None)
            if base is None:
                for archive in a.base:
                    candidate = extract(archive, name)
                    if candidate is not None and len(candidate) == old and zlib.crc32(candidate) == crc:
                        base, base_name = candidate, archive.name
                        break
            if base is None: raise ValueError('No source with required size/CRC: '+name)
            data = apply(record, base); target[name] = data
            members.append(dict(name=name, size=len(data), sha256=sha(data),
                evidence='direct official full-file record' if record[3] == 1
                         else 'official delta applied to size/CRC-validated base'))
            evidence.append(dict(name=name, installerMember=mapping[name], recordSha256=sha(record),
                mode=record[3], baseSize=old, baseCrc32=f'{crc:08x}', baseSha256=sha(base),
                baseSource=base_name, targetSize=len(data), targetSha256=sha(data)))
        fixture = a.output/(a.installer.stem+'.probe.mpq'); fixture.write_bytes(fixture_mpq(target))
        stream = a.output/(a.installer.stem+'.bin')
        subprocess.run([str(a.probe), str(fixture), str(stream)], check=True, timeout=30)
        canonical = stream.read_bytes(); at = len(bytes.fromhex(schema['magicHex']))
        for _ in range(schema['coreMembers']):
            length = struct.unpack_from('<I', canonical, at)[0]; at += 4+length
            length = struct.unpack_from('<I', canonical, at)[0]; at += 4
            if length != 0xffffffff: at += length
        row = dict(version=a.version, product=a.product, path=str(fixture.resolve()),
            archiveSha256=None, fixtureSha256=sha(fixture.read_bytes()), archiveSize=fixture.stat().st_size,
            coreSha256=sha(canonical[:at]), detailSha256=sha(canonical), source='official-installer-decoded',
            members=members, sourceUrl=a.source_url, installerSha256=sha(installer), installerSize=len(installer),
            patchListSha256=sha(listing), patchCommandSha256=sha(command) if command else None,
            patchTextSha256=sha(patchtext) if patchtext else None,
            patchDeclaration=next((l for l in command.decode(errors='replace').splitlines()
                                   if l.startswith('PatchVersion')), None) if command else None,
            reconstructionEvidence=evidence,
            decoderSha256=sha((ROOT/'scripts/bnupdate_delta119.py').read_bytes()))
        output = a.output/(a.installer.stem+'.json')
        output.write_text(json.dumps(row, indent=2)+'\n')
        print('Reconstructed', a.version, a.product, row['detailSha256'], output)


if __name__ == '__main__': main()
