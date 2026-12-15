"""Classify observed original-map failures without treating rejection as playability."""
import re

EUD_DIAGNOSTIC = re.compile(
    r'^EUD compatibility: unsupported (.+) at (0x[0-9A-F]{8}) '
    r'\(trigger 0x[0-9A-F]{8}, player \d+, frame \d+\)\.$')

# These are independently inspected authored capabilities, not a wildcard for
# every fault. A bad pointer from an unresolved bootstrap remains a runtime gap.
KNOWN_UNSUPPORTED = {
    'EndWar2014': {
        ('memory write', '0x005A49D8'): 'Original x86 injection payload writes machine-code bytes into CUnit storage.',
        ('memory write', '0x005A49DC'): 'Original trigger 17 action 10 writes the next dword of its x86 injection payload into CUnit storage.',
    },
}

def classify_failure(map_id, text):
    for line in text.splitlines():
        message = line.removeprefix('FAIL: ').removeprefix('FAIL ').strip()
        match = EUD_DIAGNOSTIC.fullmatch(message)
        if not match:
            continue
        reason = KNOWN_UNSUPPORTED.get(map_id, {}).get(match.groups())
        if reason:
            return 'unsupported_eud_capability', reason, message
        return 'unresolved_eud_runtime_gap', 'Executed EUD failed; the diagnostic alone does not establish whether the map requires an unsupported capability or the interpreter is incomplete.', message
    return 'engine_gap', 'The run failed an assertion, crashed or timed out without a verified unsupported-capability diagnostic.', text[-1800:]
