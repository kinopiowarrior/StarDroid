"""Deterministic PKWARE DCL tail encoder for the audited Poker map repair.

The fixed binary length/distance codes below are the inverse of the decoder
already shipped in native-engine/data_loading.h, decompress(), get_length() and
get_distance(). They were exhaustively checked against that decoder's switch
branches (32,768 possible input prefixes). No external compressor or downloaded
third-party source is used. The Python encoder is newly written; the fixed
compression code tables introduce no additional third-party dependency.

Only binary DCL MPQ sectors (mask 0x08, literal mode 0, dictionary bits 4..6)
are accepted. The encoder preserves complete original tokens covering a required
compressed prefix, then minimizes the remaining encoded bit count by dynamic
programming over literals and every feasible length/distance match. It emits a
normal DCL end marker and verifies its output. Cipher-state repair and the
map-specific six-byte edit audit belong to the caller.
"""
from bisect import bisect_left


def _codes():
    lengths = {i: pair for i, pair in enumerate(
        ((5, 3), (3, 2), (1, 3), (6, 3), (10, 4), (2, 4), (12, 4), (20, 5)))}
    for start, stop, code, step, bits in (
        (8, 10, 4, 32, 6), (10, 14, 24, 32, 7), (14, 22, 8, 32, 8),
        (22, 38, 48, 64, 10), (38, 70, 16, 64, 11),
        (70, 134, 32, 64, 12), (134, 262, 64, 128, 14),
        (262, 518, 0, 128, 15),
    ):
        for value in range(start, stop):
            lengths[value] = (code + step * (value - start), bits)
    distance_values = (
        3, 13, 5, 25, 9, 17, 1, 62, 30, 46, 14, 54, 22, 38, 6, 58,
        26, 42, 10, 50, 18, 34, 66, 2, 124, 60, 92, 28, 108, 44, 76, 12,
        116, 52, 84, 20, 100, 36, 68, 4, 120, 56, 88, 24, 104, 40, 72, 8,
        240, 112, 176, 48, 208, 80, 144, 16, 224, 96, 160, 32, 192, 64, 128, 0,
    )
    distance_bits = (2,) + (4,) * 2 + (5,) * 4 + (6,) * 15 + (7,) * 26 + (8,) * 16
    return lengths, dict(enumerate(zip(distance_values, distance_bits)))


CODES = _codes()
DECODE = tuple({(code, bits): value for value, (code, bits) in table.items()}
               for table in CODES)


class _Reader:
    def __init__(self, data, position=0):
        self.data, self.position = data, position

    def read(self, count):
        if self.position + count > len(self.data) * 8:
            raise ValueError("Truncated DCL stream")
        value = 0
        for bit in range(count):
            value |= ((self.data[self.position // 8] >> (self.position % 8)) & 1) << bit
            self.position += 1
        return value

    def code(self, table):
        value = 0
        for count in range(1, 16):
            value |= self.read(1) << (count - 1)
            if (value, count) in DECODE[table]:
                return DECODE[table][value, count]
        raise ValueError("Invalid DCL code")


class _Writer:
    def __init__(self, prefix, bits):
        self.data, self.position = bytearray(prefix), bits

    def add(self, value, count):
        for bit in range(count):
            if self.position // 8 >= len(self.data):
                self.data.append(0)
            self.data[self.position // 8] &= ~(1 << (self.position % 8)) & 255
            self.data[self.position // 8] |= ((value >> bit) & 1) << (self.position % 8)
            self.position += 1

    def code(self, table, value):
        self.add(*CODES[table][value])

    def finish(self):
        return bytes(self.data[:(self.position + 7) // 8])


def decode_sector(chunk, output_size=4096):
    """Return decoded bytes, token boundaries and final data-bit position.

    A normal end marker is required. Trailing allocation bytes are ignored, as
    they are by MPQ's DCL stream; the caller owns their cipher-state constraints.
    """
    if len(chunk) < 3 or chunk[:2] != b"\x08\x00" or chunk[2] not in (4, 5, 6):
        raise ValueError("Expected a binary PKWARE DCL MPQ sector")
    if not 0 < output_size <= 4096:
        raise ValueError("Repair codec accepts sectors of at most 4096 bytes")
    reader, output, tokens = _Reader(chunk, 24), bytearray(), []
    while len(output) < output_size:
        bit_start, output_start = reader.position, len(output)
        if reader.read(1):
            length = reader.code(0) + 2
            if length == 519:
                raise ValueError("DCL stream ended before the requested output")
            low = 2 if length == 2 else chunk[2]
            distance = (reader.code(1) << low) + reader.read(low) + 1
            if distance > len(output) or len(output) + length > output_size:
                raise ValueError("Invalid DCL copy bounds")
            for _ in range(length):
                output.append(output[-distance])
        else:
            output.append(reader.read(8))
        tokens.append((output_start, len(output), bit_start, reader.position))
    data_end = reader.position
    if reader.read(1) != 1 or reader.code(0) != 517:
        raise ValueError("DCL stream lacks a normal end marker")
    return bytes(output), tokens, data_end


def recompress_sector(original, raw, preserved_prefix_bytes=0):
    """Encode a modified raw sector while preserving an original byte prefix.

    The original compression mask, literal mode and dictionary are retained.
    Return (compressed_stream, audit). Padding up to the original allocation is
    not added here: the caller must choose it to preserve overlapping metadata.
    """
    raw = bytes(raw)
    decoded, tokens, _ = decode_sector(original, len(raw))
    if not 0 <= preserved_prefix_bytes <= len(original):
        raise ValueError("Invalid preserved-prefix size")
    boundaries = [token for token in tokens if token[2] >= preserved_prefix_bytes * 8]
    if not boundaries:
        raise ValueError("No editable token remains after the required prefix")
    start, _, prefix_bits, _ = boundaries[0]
    if decoded[:start] != raw[:start]:
        raise ValueError("Requested data edits overlap the immutable prefix")
    size = len(raw)
    cost = [10**9] * (size + 1)
    cost[size] = 1 + CODES[0][517][1]  # Normal DCL end marker.
    choices = [None] * (size + 1)
    positions = {}
    for pos in range(size - 1):
        positions.setdefault(raw[pos:pos + 2], []).append(pos)
    dictionary = 64 << original[2]
    for pos in range(size - 1, start - 1, -1):
        cost[pos], choices[pos] = 9 + cost[pos + 1], (1, 0)
        if pos + 1 == size:
            continue
        previous = positions[raw[pos:pos + 2]]
        at = bisect_left(previous, pos)
        maximum = min(518, size - pos)
        best_distance = [None] * (maximum + 1)
        for source in reversed(previous[:at]):
            distance = pos - source
            if distance > dictionary:
                break
            low_match, high_match = 2, maximum
            while low_match < high_match:
                middle = (low_match + high_match + 1) // 2
                if raw[source:source + middle] == raw[pos:pos + middle]:
                    low_match = middle
                else:
                    high_match = middle - 1
            for length in range(2, low_match + 1):
                if length == 2 and distance > 256:
                    continue
                low = 2 if length == 2 else original[2]
                distance_cost = CODES[1][(distance - 1) >> low][1] + low
                old = best_distance[length]
                if old is None or distance_cost < old[0]:
                    best_distance[length] = (distance_cost, distance)
            # Distance-code lengths never decrease with distance. A nearest
            # full-suffix match is optimal for every remaining match length.
            if low_match == maximum:
                break
        for length in range(2, maximum + 1):
            if best_distance[length] is None:
                continue
            distance_cost, distance = best_distance[length]
            candidate = 1 + CODES[0][length - 2][1] + distance_cost + cost[pos + length]
            if candidate < cost[pos]:
                cost[pos], choices[pos] = candidate, (length, distance)
    writer = _Writer(original[:(prefix_bits + 7) // 8], prefix_bits)
    pos = start
    while pos < size:
        length, distance = choices[pos]
        if length == 1:
            writer.add(0, 1)
            writer.add(raw[pos], 8)
        else:
            writer.add(1, 1)
            writer.code(0, length - 2)
            low = 2 if length == 2 else original[2]
            writer.code(1, (distance - 1) >> low)
            writer.add((distance - 1) & ((1 << low) - 1), low)
        pos += length
    writer.add(1, 1)
    writer.code(0, 517)
    result = writer.finish()
    if decode_sector(result, size)[0] != raw:
        raise ValueError("Encoded DCL sector failed its round-trip check")
    if result[:preserved_prefix_bytes] != original[:preserved_prefix_bytes]:
        raise ValueError("Encoded DCL sector changed its required prefix")
    if len(result) > len(original):
        raise ValueError("Encoded DCL sector exceeds the original allocation")
    return result, {
        "prefixOutputBytes": start, "prefixBits": prefix_bits,
        "streamBits": writer.position, "streamBytes": len(result),
        "allocation": len(original), "slackBytes": len(original) - len(result),
    }
