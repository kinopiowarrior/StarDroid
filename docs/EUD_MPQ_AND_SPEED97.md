# Additional original-map compatibility in test97

## Protected classic MPQ archives

The unchanged SCMSCX map [Korean Zombie Invasion2.2](https://scmscx.com/map/63gTbhtT) has SHA256 `f549de7a48ddcfb36bcca21698aa948d5760268fb4cdbbbf18921f66a068a62e`. Its real MPQ header is at512; the signature at0 is a decoy. It relies on classic32-bit offset addition, table-index multiplication overflow, masked x86 shift counts, and locale/platform selection among duplicate filename hashes. Its compressed-size fields are `0xffffffff`; the sector offset tables contain the actual bounded data extents.

The parser now models those defined classic behaviors explicitly. It retains empty/deleted hash sentinels, ignores the platform reserved byte, prefers the port's English/Windows locale over neutral entries, and preserves a localized-only archive fallback. Sector-compressed reads validate every offset against the actual file, independently of the unused compressed-size field. Raw entries retain strict physical size checks. No input archive is edited, repaired or repacked.

Primary implementation references:

- [StormLib SBaseFileTable.cpp](https://github.com/ladislav-zezula/StormLib/blob/master/src/SBaseFileTable.cpp): `ConvertMpqHeaderToFormat4`, classic32-bit negative table offsets, and `GetHashEntryLocale`.
- [StormLib SFileOpenArchive.cpp](https://github.com/ladislav-zezula/StormLib/blob/master/src/SFileOpenArchive.cpp): `BLOCK_INDEX_MASK`, classic file-offset mask and sector-size calculation.
- [StormLib SBaseCommon.cpp](https://github.com/ladislav-zezula/StormLib/blob/master/src/SBaseCommon.cpp): `AllocateSectorOffsets` explicitly documents that original Storm does not consult the compressed-size field when reading sector-compressed files.

`tests/run_mpq97.py` generates original synthetic fixtures with wrapped tables/files, encrypted fixed keys, decoy hashes, raw compressed-length values and malformed extents. It also checks downloaded original archives against the repository's published MPQ and extracted CHK SHA256 values. Zombie's unchanged extracted CHK is1,594,830 bytes with SHA256 `8705d59404df461e27afba2be13691e470567c5af659fcab6ad414f2da28f70a`.

## Authored game speed

The unchanged community map `炮塔防御1.9.scx` writes21 to `0x5124F0`. The supplied1.16.1 executable's seven DWORDs at `0x5124D8` are167,111,83,67,56,48,42. These are the actual game-frame intervals. The adjacent replay-delay table is distinct and is not aliased to this adapter.

All seven raw DWORDs are canonical game state. Masked writes preserve untouched bits; reads never clamp the authored value. The pacing accessor returns0 for an unchanged entry so ordinary user speed settings remain effective. At the presentation boundary only, changed values are converted to a positive signed millisecond delay. Native value44 takes the selected speed index; index6 is the fastest entry. Solo, host lockstep pacing and replay presentation request the corresponding value; simulation ticks and text expiry remain deterministic logical frames.

Schema10 saves and hashes the seven values; older saves migrate to the original retail defaults. Raw zero and high-bit transient DWORDs remain readable and saveable. Focused checks are in `native_eud_speed97.cpp`; original map runs separately verify that authored triggers reach this adapter.

## Invincible resources with an extended owner

Zombie UNIT record236 is an invincible type177 mineral field at7841,4113 with2,000 minerals and raw owner207. The original1.16.1 UNIT creation path at4CD740 passes that owner unchanged; unit initialization stores it at CUnit+4C. Live count488C25 and completed count488D7C index the original per-type tables with `type*12+rawOwner`. Thus type177/owner207 aliases type194/player3, not a new player slot.

The bounded adapter preserves that exact alias, the raw map-owner identity, normal resource rendering/mining and the real resource amount. Original resource DAT entries176–178/188 have Neutral group128, zero supply and no men/building/factory group bits, so they do not modify aggregate, supply or score counters. Resource removal and ownership transfer reverse the projected type counters; ordinary real-owner transfers clear the raw identity. The existing canonical death table handles the equivalent death-counter alias. Every touched address is validated before committing, and changed resource DAT layouts, vulnerable/temporary/dying resource records and unsupported active units remain rejected.

Physical unit lists continue to use native Neutral owner11. The retail out-of-range linked-list-head write at6283F8+4*207 (628734) is deliberately not applied to native memory. Maps depending on that separate out-of-range pointer side effect remain outside this bounded compatibility model. This limitation is not represented as additional player support.
