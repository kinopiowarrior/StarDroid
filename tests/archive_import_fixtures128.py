"""Synthetic ZIP metadata fixtures; no game data or proprietary archive fixtures."""
from pathlib import Path
import struct
import zipfile
import zlib


def make(directory):
    directory = Path(directory)
    directory.mkdir(parents=True, exist_ok=True)

    def archive(name, entries, compression=zipfile.ZIP_STORED):
        with zipfile.ZipFile(directory / name, "w", compression=compression) as out:
            for path, data in entries:
                out.writestr(path, data)

    archive("stored.zip", [("Outer/Map.scx", b"map-one"), ("Outer/other.txt", b"ignored")])
    archive("deflated.zip", [("maps/日本語.scx", b"map-two" * 100), ("maps/", b"")], zipfile.ZIP_DEFLATED)
    archive("backslash.zip", [(r"Maps\Case.SCX", b"map-three")])
    archive("ignored.zip", [("ignore.txt", b"nothing")])
    archive("empty.zip", [])
    archive("traversal.zip", [("../outside.scx", b"escape")])
    archive("absolute.zip", [("/outside.scx", b"escape")])
    archive("drive.zip", [("C:/outside.scx", b"escape")])
    archive("dot.zip", [("maps/./outside.scx", b"escape")])
    archive("empty-component.zip", [("maps//outside.scx", b"escape")])
    archive("ignored-traversal.zip", [("map.scx", b"valid"), ("../ignored.txt", b"escape")])
    archive("case-duplicate.zip", [("Map.scx", b"one"), ("map.scx", b"two")])
    archive("slash-duplicate.zip", [("maps/map.scx", b"one"), (r"maps\map.scx", b"two")])
    archive("directory-collision.zip", [("maps", b"one"), ("maps/map.scx", b"two")])
    archive("reverse-directory-collision.zip", [("maps/map.scx", b"two"), ("maps", b"one")])
    archive("unicode-duplicate.zip", [("caf\u00e9.scx", b"one"), ("cafe\u0301.scx", b"two")])
    archive("oversized.zip", [("large.scx", b"x" * 8192)])
    archive("aggregate.zip", [("one.scx", b"x" * 3000), ("two.scx", b"y" * 3000)])
    archive("entry-limit.zip", [(f"map{i}.scx", b"x") for i in range(8)])
    archive("many-maps.zip", [(f"collection/map{i:04}.scx", bytes([i % 251])) for i in range(2501)])
    archive("bzip.zip", [("map.scx", b"map")], zipfile.ZIP_BZIP2)
    for special, mode in [("symlink.zip", 0o120777), ("fifo.zip", 0o010600)]:
        with zipfile.ZipFile(directory / special, "w") as out:
            info = zipfile.ZipInfo("link.scx")
            info.create_system = 3
            info.external_attr = mode << 16
            out.writestr(info, b"../../outside")

    original = (directory / "stored.zip").read_bytes()
    central = original.index(b"PK\x01\x02")
    data_at = 30 + struct.unpack_from("<H", original, 26)[0] + struct.unpack_from("<H", original, 28)[0]
    corrupt = bytearray(original)
    corrupt[data_at] ^= 1
    (directory / "bad-crc.zip").write_bytes(corrupt)
    (directory / "truncated.zip").write_bytes(original[:-9])
    encrypted = bytearray(original)
    struct.pack_into("<H", encrypted, 6, struct.unpack_from("<H", encrypted, 6)[0] | 1)
    struct.pack_into("<H", encrypted, central + 8, struct.unpack_from("<H", encrypted, central + 8)[0] | 1)
    (directory / "encrypted.zip").write_bytes(encrypted)

    archive("ignored-crc.zip", [("good.scx", b"good"), ("bad.bin", b"bad-payload")])
    ignored = bytearray((directory / "ignored-crc.zip").read_bytes())
    ignored[ignored.index(b"bad-payload")] ^= 1
    (directory / "ignored-crc.zip").write_bytes(ignored)

    # A small, genuinely ZIP64 central directory/end record exercises the
    # extended metadata path without allocating a multi-gigabyte fixture.
    name = b"zip64.scx"
    payload = b"zip64-map"
    crc = zlib.crc32(payload) & 0xFFFFFFFF
    local_extra = struct.pack("<HHQQ", 1, 16, len(payload), len(payload))
    local = struct.pack("<IHHHHHIIIHH", 0x04034B50, 45, 0, 0, 0, 0, crc,
                        0xFFFFFFFF, 0xFFFFFFFF, len(name), len(local_extra)) + name + local_extra + payload
    extra = struct.pack("<HHQQQ", 1, 24, len(payload), len(payload), 0)
    cd = struct.pack("<IHHHHHHIIIHHHHHII", 0x02014B50, 45, 45, 0, 0, 0, 0, crc,
                     0xFFFFFFFF, 0xFFFFFFFF, len(name), len(extra), 0, 0, 0, 0, 0xFFFFFFFF) + name + extra
    end64_at = len(local) + len(cd)
    end64 = struct.pack("<IQHHIIQQQQ", 0x06064B50, 44, 45, 45, 0, 0, 1, 1, len(cd), len(local))
    locator = struct.pack("<IIQI", 0x07064B50, 0, end64_at, 1)
    end = struct.pack("<IHHHHIIH", 0x06054B50, 0, 0, 0xFFFF, 0xFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0)
    (directory / "zip64.zip").write_bytes(local + cd + end64 + locator + end)
