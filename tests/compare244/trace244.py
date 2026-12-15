"""Read a case at a time. Offsets are little endian PC unit offsets."""
import hashlib
import struct
from pathlib import Path

HERE = Path(__file__).resolve().parent
CASES = [tuple(s.split('\t')) for s in (HERE/'cases.tsv').read_text().splitlines()]
# Trace slots 0xf0 and 0xf4 hold player minerals and gas. The last three
# words are the global RNG and the order and secondary processing counters.
COMMON = [(8,12),(16,20),(24,92),(96,102),(132,167),(168,176),
          (196,200),(204,208),(220,225),(226,228),(240,248),
          (260,264),(272,284),(288,304),(332,336)]

def offsets(unit):
    spans = COMMON.copy()
    if unit >= 106:
        spans.append((200,204))
    if unit in (110,149,157,176,177,178,188):
        spans.append((208,212))
    return spans

def width(key):
    mode = int(key.split()[1])
    return 2 if 50 <= mode < 2000 or mode >= 3000 else 1

def read(path):
    key = None
    with path.open('rb') as stream:
        for row in stream:
            if row.startswith(b'! '):
                if key is not None:
                    yield key, frames
                key = row[2:].strip().decode()
                frames = []
                n = width(key)
            elif row.startswith(b'@ '):
                _, f, rng, counter, other, buf = row.split()
                data = struct.pack('<87I', *struct.unpack('>84I',bytes.fromhex(buf.decode())),
                                   int(rng),int(counter),int(other))
                if len(frames) == int(f):
                    frames.append([])
                if len(frames) != int(f)+1 or len(frames[-1]) >= n:
                    raise ValueError(f'Bad frame number in {key} at {f}')
                frames[-1].append(data)
            elif not row.startswith((b'+ ',b'openbw_init:')):
                raise ValueError(f'Unexpected trace record {row[:80]}')
    if key is not None:
        yield key, frames

def projected(row, fields):
    # Sprite pointer on PC, sprite XY (always nonzero on this map) for native.
    # Freed slots can contain stale bytes until reuse. Their absence is checked.
    if not any(row[12:16]):
        return bytes([0])
    return bytes([1]) + b''.join(row[l:h] for l,h in fields)

def samples(seq, spans, limit):
    if len(seq) != limit+1 or any(len(frame)!=len(spans) for frame in seq):
        raise ValueError(f'Expected {limit+1} full frames, got {len(seq)}')
    for frame in seq[1:]:
        yield b''.join(projected(b, fields) for b, fields in zip(frame,spans)) + frame[0][336:348]

def digest(values):
    return hashlib.sha256(b''.join(values)).hexdigest()
