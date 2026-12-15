# Encoded weapon data and signed dimensions in test100

Compiled trigger programs can temporarily encode native DAT fields before
decoding them. The weapon hit-effect adapter now preserves the entire raw byte
for all130 entries. It no longer rejects a write merely because the stored
value is not a usable effect yet. Masked writes, save overlays and synchronized
hashes retain the exact bytes. The actual bullet-impact consumer still rejects
unsupported effects explicitly. This adds storage compatibility, not new
weapon effects.

The pinned1.16.1 executable loads that byte at impact and dispatches through a
25-entry table. Values above24 and entries19,20,23 go to its fatal damage
diagnostic. The native consumer keeps the same unsupported boundary.

All four collision extents for all228 unit types now use signed16 conversion,
matching the existing native DAT loader and the original collision-boundary
instructions. Negative values no longer become invalid unsigned coordinates.
The maximum native search bounds are refreshed after changes as before. This
does not change the separate building-placement-size adapter or claim to
reproduce every overflowing/reversed collision-box combination in retail.

The new Single Dark Defense original map exposed both boundaries: an encoded
packed hit-effect write followed by signed dimension subtraction during its
startup triggers. No map filename, hash, or replacement trigger is consulted by
either adapter. Original-map progress and remaining failures are reported by
the separate corpus tests.

`run_eud_staging100.py` checks all130 weapon rows and228 dimension rows, packed
neighbors and padding, native signed collision bounds, consumed invalid effects,
saved encoded state, real movement and exact replay from two viewpoints.
`inspect_eud_staging100.py` verifies11 static instruction witnesses and all25
impact dispatch entries against the supplied executable without executing it.
The generated CC0 scene intentionally leaves one unused weapon byte encoded and
restores the Marine effect in the same trigger before gameplay consumes it.

Dying CUnit records retain a readable owner/order tuple. Legacy subtract-and-restore
readers now use the same bounded temporary shadow contract as other readonly
fields. The original tuple is restored before the trigger pass ends; permanent
changes still fail and native dying-unit ownership is never transferred. This
also addresses an observed Sniper SanctuaryII bootstrap reader. It does not
expose writable free-unit storage or resurrect removed units.
