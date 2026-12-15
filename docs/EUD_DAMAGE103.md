# Mutable damage-size factors in test103

Random Hero Defense's Modern test102 report stopped on a write to `0x00515BA0`.
That address is the small-size factor in the explosive-damage record.
Test103 maps the complete five-record damage table and connects its values to
native weapon HP damage; it does not replace any map triggers.

## Exact layout

The table is **100 bytes at `0x00515B84`**, ending immediately before
`0x00515BE8`. Each 20-byte record has a type-ID DWORD followed by four factor
DWORDs for independent, small, medium and large unit sizes. The consumer uses
`0x00515B88 + damageType * 20 + unitSize * 4`; the stored type ID is metadata,
not an indirection. All 25 words support reads, raw writes, masked writes and
transactional dry runs. Adjacent memory is not admitted.

The initial records are:

| Type | ID | Independent | Small | Medium | Large |
|---|---:|---:|---:|---:|---:|
| Independent | 0 | 0 | 0 | 0 | 0 |
| Explosive | 1 | 0 | 128 | 192 | 256 |
| Concussive | 2 | 0 | 256 | 128 | 64 |
| Normal | 3 | 0 | 256 | 256 | 256 |
| Ignore armor | 4 | 0 | 256 | 256 | 256 |

A factor of 256 is 100%. The native EUD weapon consumer applies the live table
after shields and armor, with the existing half-HP minimum after scaling.
Ignore-armor remains the weapon type's separate rule. Multiplication preserves
the low 32 bits before a logical right shift by eight, matching the inspected
retail instructions even for encoded/overflowing DWORDs. No signed C++ overflow
is used. Ordinary non-EUD sessions retain their prior damage implementation.

## Save and synchronization

The table lives in each game's EUD simulation state. Schema16 retains every
word. Reading older schemas resets the table to retail defaults, including when
restoring over a modified live session. Modified factors and metadata participate
in lockstep hashes; an untouched table preserves the earlier hash projection.
Replay reexecutes authored table writes. A new game starts with independent
defaults rather than inheriting previous map modifications.

## References

The implementation is independently written from these layout/behavior facts;
no third-party implementation code was copied.

- [GPTP weapon damage](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/weapons/weapon_damage.cpp)
  specifies record metadata, four factors and their damage consumer.
- [Teippi offsets](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets.h)
  identifies the factor base. Its flat 5×5 declaration alone is insufficient
  to infer the exact beginning/end of the complete records.
- The caller-owned 1.16.1 executable confirms all 100 initial bytes and the
  consumer at `0x00479A38`; `IMUL` at `0x00479A56` and `SHR` at
  `0x00479A59` establish raw arithmetic. Exact input hash and inspected bytes
  are in `tests/eud_damage103_reference.json`. The executable is not distributed.

## Checks and limits

`tests/run_eud_damage103.py` runs the real field adapter and native HP consumer
without game assets. It checks all 25 records, packed writes and boundaries,
all 20 type/size pairs with default/custom/zero factors, armor ordering,
ignore-armor, raw multiplication wrap, copy preservation and map isolation.

`tests/run_eud_damage_integration103.py` runs the original CC0 fixture generated
by `tests/create_eud_damage103.py` using caller-provided game assets. It checks
authored writes, hash changes, schema15 migration, save continuation and replay.
Current machine-readable results are in `validation/eud-damage103.json` and
`validation/eud-damage_integration103.json`.

These are scoped subsystem checks. They are not a claim that Random Hero Defense
finishes a playthrough. Its Classic null-memory guard and other later boundaries
remain separate. The Keys Movement upward problem and Sniper Sanctuary's
`0x0059CC78` write are not fixed by this table.
