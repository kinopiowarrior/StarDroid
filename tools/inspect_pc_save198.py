#!/usr/bin/env python3
"""Read the startup and object-pool inventory of a PC format-109/version-4 save."""
import argparse
import hashlib
import json
import struct
import zlib
from pathlib import Path


def require(ok, message):
    if not ok:
        raise ValueError(message)


class Reader:
    def __init__(self, data):
        self.data, self.at = data, 0

    def take(self, n):
        require(0 <= n <= len(self.data) - self.at, "Short save field")
        self.at += n
        return self.data[self.at-n:self.at]

    def number(self, n=4):
        return int.from_bytes(self.take(n), "little")

    def section(self, size):
        require(0 <= size <= 16 << 20, "Save section outside inventory bounds")
        crc, count = self.number(), self.number()
        require(count == (size+8191)//8192, "Save section block count mismatch")
        decoded = bytearray()
        for _ in range(count):
            want = min(8192, size-len(decoded))
            block = self.take(self.number())
            if len(block) != want:
                codec = zlib.decompressobj()
                block = codec.decompress(block, want+1)
                require(codec.eof and not codec.unused_data and len(block)==want, "Unsupported or incomplete compressed save block")
            decoded.extend(block)
        require((zlib.crc32(decoded)^0xffffffff)==crc, "Save section checksum mismatch")
        return decoded


def inspect(path):
    require(path.stat().st_size <= 128<<20, "Save exceeds 128 MiB")
    data = path.read_bytes()
    end = data.find(b'\x1a',0,65536)
    require(end >= 0, "Missing PC save banner")
    src = Reader(data)
    banner = src.take(end+1).decode("ascii","replace")
    require(src.number()==0x006d0004, "Requires PC format 109 version 4")
    info = src.section(181)
    require(struct.unpack_from("<HH",info)==(109,4), "Game information version disagrees")
    trailer = src.number()
    players, world, slot = src.section(12*36), src.section(0x17700), src.number()
    require(src.at <= trailer <= len(data), "Invalid save trailer offset")
    parts = Reader(src.take(trailer-src.at))
    tags, limits = {}, None
    while src.at < len(data):
        tag = src.take(4).decode("ascii")
        require(tag not in tags and len(tags)<32, "Duplicate or excessive save trailer tags")
        value = src.take(src.number()); tags[tag]=len(value)
        if tag=="LMTS":
            decoded = Reader(value)
            limits=list(struct.unpack("<7I",decoded.section(28)))
            require(decoded.at==len(value), "Trailing limits data")
    require(limits and 0<limits[3]<=3400, "Unsupported save unit capacity")
    def pool(label, count, entry, limit, key_size=2):
        require(0<=count<=limit, "Unsupported "+label+" pool size")
        raw=parts.section(count*entry) if count else b""
        ids=[int.from_bytes(raw[i:i+key_size],"little") for i in range(0,len(raw),entry)]
        require(len(set(ids))==count and all(0<=x<limit for x in ids), "Invalid "+label+" pool index")
        return count
    counts={}
    counts["images"]=pool("image",parts.number(2),0x42,limits[0])
    counts["sprites"]=pool("sprite",parts.number(2),0x26,limits[1])
    parts.take(256*2*4)
    for label,width,limit in (("mapThingies",18,limits[2]),("thingies",18,limits[6]),("flingies",78,65536)):
        counts[label]=pool(label,parts.number(2),width,limit)
    parts.section(limits[3])
    counts["units"]=pool("unit",parts.number(),0x154,limits[3],4)
    parts.take((1+8+12)*4)
    counts["bullets"]=pool("bullet",parts.number(2),0x72,limits[4])
    active=[p for p in range(12) if players[p*36+8] in (1,2,5,6)]
    return {"file":path.name,"sha256":hashlib.sha256(data).hexdigest(),"versionBanner":next((line.strip("* ") for line in banner.splitlines() if "Version " in line),""),"format":109,"version":4,
            "frame":struct.unpack_from("<I",world,0x14c)[0],"elapsedSeconds":struct.unpack_from("<I",world,0x150)[0],
            "mapTiles":list(struct.unpack_from("<HH",world,0xe4)),"rng":struct.unpack_from("<I",info,4)[0],
            "recordSlot":slot,"occupiedOrComputerRecordSlots":active,"capacity":limits,"allocated":counts,
            "trailerFields":tags,"worldBytesAfterBulletPool":len(parts.data)-parts.at}

if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("save",type=Path,nargs="+")
    print(json.dumps([inspect(p) for p in ap.parse_args().save],indent=2))
