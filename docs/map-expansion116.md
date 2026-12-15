# Map expansion admission (test116)

The StarCraft map browser only lists maps whose readable scenario content is confirmed as Classic-compatible by the static classifier. Brood War lists Classic, Brood War and unclassified maps. The filter applies before the selected category (All, UMS, EUD, Melee or Unclassified) is displayed; importing a BW map while browsing Classic does not select it or change the expansion. The List Options status counts the visible rows, including a bundled row if present, and no longer shows the import count.

`MapExpansion116.java` and `native/map_compat116.h` implement the same bounded scanner. Classification uses CHK content rather than the `.scm`/`.scx` extension or translated map name:

- VER205/206, TYPE RAWB or the three expansion tilesets require Brood War.
- In-bounds placed units and unit-type THG2 entries, active trigger unit operands and briefing portraits identify expansion unit use. Normal sprite IDs are not unit IDs. Disabled/unowned triggers are ignored; masked or extended-player Deaths operands are memory accesses, not unit IDs.
- Explicit BW unit availability, expansion custom unit/technology/upgrade settings, and expansion technology/upgrade levels also require Brood War. Merely having default expanded availability tables does not. Legacy UNIS unused slots are not positive evidence.
- Duplicate metadata sections use the final value; UNIT, THG2, TRIG and MBRF records append. The scanner bounds lengths, follows signed section jumps with cycle detection and retains already-read definite BW evidence even if a later section is opaque.
- Complete readable versions 59, 63 and 64 without expansion evidence are Classic. Missing/unsupported versions, incomplete records, invalid dimensions or unresolved protected structure are unclassified, so they are omitted from Classic.

This is conservative static metadata admission, not proof about arbitrary EUD programs. Encrypted or dynamically generated trigger code can create units not present as ordinary metadata. Such dynamic behavior remains a runtime compatibility limit. BW is still offered for incomplete classification rather than silently assuming Classic.

Catalog revision 116 stores the classification in two previously unused sidecar flag bits. Revision 0/114 records are reindexed while retaining the original added date. Maps awaiting reindex are omitted from Classic until inspection completes. Import contents and original filenames/aliases are not rewritten.

New custom/host selections, successor-scenario launches and local starts validate the selected expansion. Incoming UMS maps are checked in Java before ending the previous game, then checked again in native `configured_init` before `close_game` and expansion/global configuration changes. Failure reports that Brood War is required or that Classic compatibility could not be confirmed.

Native admission intentionally runs for UMS, where authored BW units and technology were the freeze risk. Historical releases allowed the bundled Weave Desert map to run as Classic melee. The new browser hides this BW map in Classic, but the native non-UMS path retains that historical terrain/combat combination for existing saves and replays. Applying a universal native rejection would invalidate those existing contexts. This exception does not make Weave a new Classic browser choice.

`tests/run_map_expansion116.py` executes production Java metadata/catalog and the extracted production count-rendering method, compares Java/native classification over the same fixture corpus, and exercises original maps against the real native engine. It verifies Classic Poker UMS rejection in solo/network contexts preserves the running world, the original Poker map advances 500 frames with its Dark Archon in Brood War, Blood Bath starts Classic UMS, and Classic-Weave non-UMS saves continue identically. The report records original inputs, source and binary hashes at `validation/map-expansion116.json`. These are host tests, not physical Android testing or complete Poker playthroughs.
