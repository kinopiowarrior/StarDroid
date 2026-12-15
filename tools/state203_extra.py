"""Portable fields of raw sc-recorder 0.1 trigger, EUD and AI samples."""
import struct


class Reader:
    def __init__(self, data):
        self.data = memoryview(data)
        self.pos = 0

    def take(self, size):
        if size < 0 or size > len(self.data) - self.pos:
            raise ValueError('Truncated recorder field')
        at = self.pos
        self.pos += size
        return self.data[at:self.pos]

    def unpack(self, fmt):
        fmt = '<' + fmt
        return struct.unpack(fmt, self.take(struct.calcsize(fmt)))

    def count(self, limit):
        count, = self.unpack('I')
        if count > limit:
            raise ValueError('Recorder count exceeds its field limit')
        return count

    def finish(self):
        if self.pos != len(self.data):
            raise ValueError('Trailing recorder bytes')


def trigger_fields(data, windows):
    r = Reader(data)
    fields = {'cycle': r.unpack('H')[0]}
    for p in range(8):
        fields[f'player[{p}].waiting'], fields[f'player[{p}].timer'] = r.unpack('BI')
    if windows:
        r.take(9)  # Player viewpoint, Storm player and multiplayer session flag.
    fields['replay'], = r.unpack('B')
    r.finish()
    return fields


def local_diagnostics(samples):
    if 0x800a not in samples:
        return {}
    r = Reader(samples[0x800a])
    enabled, initialized, recovered, kind, address, frame = r.unpack('BBIIIi')
    words = {}
    while r.pos < len(r.data):
        key, value = r.unpack('II')
        label = f'0x{key:08x}'
        if label in words:
            raise ValueError('Duplicate EUD watch address')
        words[label] = value
    return {'eudEnabled': bool(enabled), 'interpreterInitialized': bool(initialized),
            'recoveries': recovered, 'firstRecoveryKind': kind, 'firstRecoveryAddress': address,
            'firstRecoveryFrame': frame, 'words': words}


def emulator_present(data):
    r = Reader(data)
    _, emulator = r.unpack('IQ')
    if emulator:
        r.take(144)
    for _ in range(3):
        present, = r.unpack('B')
        if present > 1 or (present and not emulator):
            raise ValueError('Invalid EUD node presence')
        if present:
            r.take(48)
    count = r.count(65536)
    if count and not emulator:
        raise ValueError('Absent EUD emulator contains regions')
    r.take(36 * count)
    r.finish()
    return bool(emulator)


def host_words(data, watched):
    r = Reader(data)
    words = {}
    previous = -1
    for _ in range(r.count(65536)):
        key, kind, _, _, base, size, presence = r.unpack('IIQIIIB')
        if key <= previous:
            raise ValueError('Unordered EUD host regions')
        previous = key
        flags = kind & 0xffff
        if presence != (1 if flags in (4, 0x24) else 2 if flags == 2 else 0):
            raise ValueError('Invalid EUD host presence')
        if presence == 1:
            value, = r.unpack('I')
            if base in watched and size >= 4:
                words[base] = value
        elif presence == 2:
            head = r.take(64)
            for addr in watched:
                offset = addr - base
                if 0 <= offset <= min(64, size) - 4:
                    words[addr] = struct.unpack_from('<I', head, offset)[0]
    r.finish()
    return words


AI_KEYS = ('slot', 'type', 'owner', 'status', 'autoTarget', 'airStrength', 'groundStrength',
           'order', 'orderState', 'target', 'targetX', 'targetY', 'x', 'y', 'secondaryOrder')


def ai_fields(data, windows):
    r = Reader(data)
    region_count, clock = r.unpack('iI')
    fields = {'regionCount': region_count, 'elapsedSeconds': clock}
    if windows:
        for _ in range(r.count(8)):
            r.take(12 + 2500 + 8 + 32)
            r.take(r.count(5000) * 84)
    n = r.count(3400)
    fields['unitCount'] = n
    last = 0
    for _ in range(n):
        if windows:
            vals = r.unpack('IIIQIQiiiiIIIiiIII')
            vals = vals[:5] + vals[8:]
        else:
            vals = r.unpack('IIIIIIIIIIiiIII')
        slot = vals[0]
        if slot <= last or slot > 3400:
            raise ValueError('Invalid or duplicate AI unit slot')
        last = slot
        for key, value in zip(AI_KEYS[1:], vals[1:]):
            fields[f'unit[{slot}].{key}'] = value
    r.finish()
    return fields


def summary(windows, local):
    fields = sorted(windows.keys() | local.keys())
    count = 0
    first = None
    for field in fields:
        expected, actual = windows.get(field), local.get(field)
        if expected != actual:
            if first is None:
                first = {'field': field, 'windows': expected, 'local': actual}
            count += 1
    return {'compared': len(fields), 'differences': count, 'first': first}


def compare_extra(windows_samples, local_samples):
    """Inputs must be decoded RAW payloads for the identical settled replay frame."""
    result = {}
    if 9 in windows_samples and 0x8009 in local_samples:
        result['triggers'] = summary(trigger_fields(windows_samples[9], True),
                                     trigger_fields(local_samples[0x8009], False))
    eud = local_diagnostics(local_samples)
    if 10 in windows_samples and eud:
        result['eud'] = summary({'emulatorPresent': emulator_present(windows_samples[10])},
                                {'emulatorPresent': eud['interpreterInitialized']})
    if 11 in windows_samples and eud:
        watched = {int(key, 16): value for key, value in eud['words'].items()}
        observed = host_words(windows_samples[11], watched)
        # Only host values exposed at the same classic virtual address are comparable.
        w = {f'address[0x{k:08x}]': v for k,v in observed.items()}
        l = {f'address[0x{k:08x}]': watched[k] for k in observed}
        result['eud-hosts'] = summary(w, l)
    if 12 in windows_samples and 0x800c in local_samples:
        result['ai'] = summary(ai_fields(windows_samples[12], True),
                               ai_fields(local_samples[0x800c], False))
    return result
