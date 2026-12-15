#!/usr/bin/env python3
"""Create a separate Poker Defense 7 SOLO copy with its solo slot guard enabled.

Requires the small native_mission_extract executable (see docs/POKER117.md).
Only the exact supplied map is accepted. No game asset or unrelated map is changed.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import tempfile
from rebuild_mission_mpq import CRYPT, cipher, hash_name
from poker_dcl117 import decode_sector, recompress_sector


MAP_SHA256 = "15b3cf630f6aff4706d644dd39e89876d8b353d837c7579cfcf05c090fff9f37"
CHK_SHA256 = "953d9d407ded5c95d51051480599f4172c4ec1da37ca3a93ef66dae1b787da61"
REPAIRED_SHA256 = "cbae48618f1091cc1fe2d46fbe38a0b68a574f7afe9e9ee3c62effcadd1bd3d5"
# Raw trigger195 becomes P1 runtime trigger112. Its protected nonflag fields
# are deliberately left intact. 0x02 is the action-disabled bit.
CHANGES = (
    (548426, 6, 4), (548458, 22, 20), (548490, 6, 4),
    # Raw196 starts the slot transaction (MoveUnit, two SetSwitch actions).
    # Disable these too: a full return area must never admit the Token merely
    # because the guard's MoveUnit could not find room. Preserve stays enabled.
    (550826, 20, 22), (550858, 4, 6), (550890, 4, 6),
)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def cipher_step(key, seed, word):
    seed = (seed + CRYPT[1024 + (key & 255)]) & 0xffffffff
    plain = word ^ ((key + seed) & 0xffffffff)
    key = (((~key << 21) + 0x11111111) | (key >> 11)) & 0xffffffff
    return key, (plain + seed * 33 + 3) & 0xffffffff


def cipher_state(data, end):
    key, seed = hash_name("(block table)", 3), 0xeeeeeeee
    for offset in range(0, end, 4):
        key, seed = cipher_step(key, seed, struct.unpack_from("<I", data, offset)[0])
    return key, seed


def resynchronize(original, repaired):
    # This protected MPQ's block table overlaps its compressed scenario. Keep
    # the original decoder's running cipher state after each edited sector.
    # Padding is after a real DCL end marker; it is never decoded scenario data.
    offset = 47584
    key, seed = cipher_state(repaired, offset)
    _, goal = cipher_state(original, offset + 4)
    seed = (seed + CRYPT[1024 + (key & 255)]) & 0xffffffff
    plain = (goal - 33 * seed - 3) & 0xffffffff
    struct.pack_into("<I", repaired, offset, plain ^ ((key + seed) & 0xffffffff))
    assert cipher_state(repaired, offset + 4) == cipher_state(original, offset + 4)

    # Sector134 has six padding bytes. Preserve its final end-marker byte and
    # the first byte of untouched sector135 while solving two cipher words.
    offset = 47828
    key, seed = cipher_state(repaired, offset)
    _, goal = cipher_state(original, offset + 8)
    fixed_low, fixed_high = repaired[offset], original[offset + 7]
    for guess in range(1 << 24):
        first = (guess << 8) | fixed_low
        next_key, next_seed = cipher_step(key, seed, first)
        next_seed = (next_seed + CRYPT[1024 + (next_key & 255)]) & 0xffffffff
        plain = (goal - 33 * next_seed - 3) & 0xffffffff
        second = plain ^ ((next_key + next_seed) & 0xffffffff)
        if second >> 24 == fixed_high:
            struct.pack_into("<II", repaired, offset, first, second)
            break
    else:
        raise ValueError("Unable to preserve the original protected cipher state")
    assert cipher_state(repaired, offset + 8) == cipher_state(original, offset + 8)


def repair(source, destination, extractor):
    if destination.exists():
        raise ValueError("Destination exists; choose a new filename")
    original = source.read_bytes()
    if sha(original) != MAP_SHA256:
        raise ValueError("This repair only supports the exact Poker Defense 7 SOLO source map")
    with tempfile.TemporaryDirectory(prefix="poker117-") as tmp:
        chk_path = Path(tmp) / "original.chk"
        subprocess.run([str(extractor.resolve()), str(source.resolve()),
                        "staredit/scenario.chk", str(chk_path)], check=True)
        chk = chk_path.read_bytes()
        if sha(chk) != CHK_SHA256:
            raise ValueError("Native extraction did not match the audited original CHK")
        fixed = bytearray(chk)
        for offset, before, after in CHANGES:
            if fixed[offset] != before:
                raise ValueError("Guard action signature mismatch")
            fixed[offset] = after
        differences = [i for i, (a, b) in enumerate(zip(chk, fixed)) if a != b]
        assert differences == [item[0] for item in CHANGES]

        magic, header_size, _, version, shift, hash_pos, block_pos, hash_n, block_n = struct.unpack_from("<4sIIHHIIII", original)
        assert (magic, header_size, version, shift, hash_pos, block_pos, hash_n, block_n) == (b"MPQ\x1a", 32, 0, 3, 777967, 0, 1024, 49650)
        hashes = cipher(original[hash_pos:hash_pos + hash_n * 16], hash_name("(hash table)", 3))
        blocks = cipher(original[block_pos:block_pos + block_n * 16], hash_name("(block table)", 3))
        matches = []
        for slot in range(hash_n):
            a, b, locale, platform, index = struct.unpack_from("<IIHHI", hashes, slot * 16)
            if a == hash_name("staredit/scenario.chk", 1) and b == hash_name("staredit/scenario.chk", 2):
                matches.append((slot, locale, platform, index))
        assert matches == [(93, 0, 0, 49647)]
        index = matches[0][3]
        old_block = struct.unpack_from("<IIII", blocks, index * 16)
        assert old_block == (32, 777935, len(chk), 0x80000200)

        # Do not relocate the payload or either table: the map derives keys
        # from the actual Storm metadata, including scenario data_offset=32.
        sector_count = (len(chk) + 4095) // 4096
        offsets = struct.unpack_from("<" + "I" * (sector_count + 1), original, 32)
        result = bytearray(original)
        sector_audit = []
        for sector, prefix, expected_start, expected_end, expected_bytes in (
            (133, 0, 47390, 47589, 194), (134, 59, 47589, 47835, 240),
        ):
            start, end = 32 + offsets[sector], 32 + offsets[sector + 1]
            assert (start, end) == (expected_start, expected_end)
            encoded, row = recompress_sector(original[start:end], fixed[sector * 4096:(sector + 1) * 4096], prefix)
            assert len(encoded) == expected_bytes
            result[start:start + len(encoded)] = encoded
            row.update(sector=sector, absoluteStart=start, absoluteEnd=end)
            sector_audit.append(row)
        resynchronize(original, result)
        for row in sector_audit:
            start, end, sector = row["absoluteStart"], row["absoluteEnd"], row["sector"]
            decoded, _, end_bits = decode_sector(result[start:end], 4096)
            assert decoded == fixed[sector * 4096:(sector + 1) * 4096]
            assert end_bits + 16 == row["streamBits"]  # one token bit + 15-bit EOS code
        assert result[:47390] == original[:47390] and result[47835:] == original[47835:]
        assert sha(result) == REPAIRED_SHA256
        patched_blocks = cipher(result, hash_name("(block table)", 3))
        assert patched_blocks[:47388] == blocks[:47388] and patched_blocks[47836:] == blocks[47836:]
        assert struct.unpack_from("<IIII", patched_blocks, index * 16) == old_block
        constraints_path = Path(__file__).resolve().parents[1] / "tests/poker117_archive_reads.json"
        constraints = json.loads(constraints_path.read_text())
        assert constraints["originalMapSha256"] == MAP_SHA256
        for address in constraints["addresses"]:
            if 0x33000000 <= address < 0x33000000 + len(blocks):
                at = address - 0x33000000
                assert patched_blocks[at:at + 4] == blocks[at:at + 4]
        changed_archive = [i for i, (a, b) in enumerate(zip(original, result)) if a != b]

        candidate = Path(tmp) / "repaired.scx"
        candidate.write_bytes(result)
        verify = Path(tmp) / "verified.chk"
        subprocess.run([str(extractor.resolve()), str(candidate),
                        "staredit/scenario.chk", str(verify)], check=True)
        if verify.read_bytes() != fixed:
            raise ValueError("Native reopen did not recover the exact repaired CHK")
        audit = {
            "repair": "poker117-solo-slot-safety-guard",
            "originalMapSha256": sha(original), "repairedMapSha256": sha(result),
            "originalChkSha256": sha(chk), "repairedChkSha256": sha(fixed),
            "originalMapBytes": len(original), "repairedMapBytes": len(result),
            "chkBytes": len(chk), "rawTriggerIndex": 195,
            "soloRuntimeTriggerIndex": 112, "disabledEntryRawTriggerIndex": 196,
            "changedChkBytes": [{"offset": o, "before": a, "after": b} for o, a, b in CHANGES],
            "unchangedChkSections": "all bytes except the six listed TRIG action flags, including protected trailing bytes",
            "container": {"oldBlock": list(old_block), "newBlock": list(old_block),
                          "headerUnchanged": True, "hashTableUnchanged": True,
                          "archiveLengthUnchanged": True, "validMemberMetadataUnchanged": True,
                          "allOtherCompressedSectorsUnchanged": True,
                          "changedArchiveByteCount": len(changed_archive),
                          "preservedProtectorReadDwords": len(constraints["addresses"]),
                          "protectorReadAddressFixtureSha256": sha(constraints_path.read_bytes()),
                          "cipherPaddingAfterValidEndMarkers": True, "nativeReopenExact": True,
                          "recompressedSectors": sector_audit},
            "requiresNewMatch": True, "slotMachineImplemented": False,
        }
        destination.parent.mkdir(parents=True, exist_ok=True)
        with destination.open("xb") as stream:
            stream.write(result)
        return audit


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("original", type=Path)
    parser.add_argument("repaired", type=Path)
    parser.add_argument("--extractor", required=True, type=Path)
    parser.add_argument("--audit", required=True, type=Path)
    args = parser.parse_args()
    if args.audit.exists():
        parser.error("Audit path already exists")
    try:
        report = repair(args.original, args.repaired, args.extractor)
    except (ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, str(error) + "\n")
    args.audit.parent.mkdir(parents=True, exist_ok=True)
    args.audit.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))
