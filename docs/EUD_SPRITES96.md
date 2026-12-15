# Sprite and image DAT compatibility in test96

The uploaded co-op maps reach sprite/image edits after their locale and text-table setup. Their `0x006663BC` access is a packed pair of Sprites.dat image IDs, within the 517-entry table starting at `0x00666160`. Nearby compiled actions change sprite visibility, image draw functions and animation script IDs. Potato also changes image script IDs.

The game now owns separate copies of sprite and image type tables, just as it already owns unit and movement tables. Map loading rebinds each sprite's image pointer, each flingy's sprite pointer, and construction-image pointers to the local copies. Native creation, animation and rendering consume those tables. Shared imported templates remain unchanged when a map edits a field or when another map starts. Save restore resets the same fixed-size backing arrays to their per-map baseline before replaying the saved DAT edits; older pointer-table indices retain the same order and counts.

Supported fields are the six sprite tables (image ID, visibility byte, selection circle, health-bar length, selection vertical offset and the imported unknown byte), image visibility/clickability/directional/full-iscript flags, draw function, supported remapping modes, and validated imported animation script IDs. Sprite image IDs must reference a real image. Image script IDs must exist in the imported iscript data. Raw flag bytes are retained; native directional, clickable and full-iscript behavior uses bit 0, while visibility uses the byte's zero/nonzero value. Writes are checked across every field in the dword before any field is changed. Documented alignment padding stays zero.

The drawing-function and remapping addresses need particular care: `0x00669E28` is the draw-function byte table and `0x00669A40` is the remapping byte table. Some offset-list headings put the alternate names in parentheses and are easy to misread. The uploaded retail 1.16.1 executable directly confirms the distinction: instructions at `0x004D5AD0` and `0x004D5AE0` compare `0x00669E28` entries against drawing functions 14 and 9, and `0x004D5AE9` then loads `0x00669A40` as a palette index. The co-op action at `0x0066A1F0` subtracts 8 from image 971's drawing function, changing 9 to 1.

Remapping 0 now renders the original pixels without indexing a negative blend-table slot. Modes 1–5 use the existing native blend tables. Other new remapping values remain unsupported; original untouched bytes are retained in packed reads and writes. This does not claim arbitrary GRP filename changes, LO-table replacement or custom iscript bytecode.

Run `tests/run_eud_sprites96.py --data CORE_DIRECTORY --map 'Training(PVE).scx'`. The regression checks every exposed native sprite/image entry, pointer isolation, actual sprite creation and script selection, software-rendered pixels, atomic bounds, clean/mutated save restore, and subsequent map loading. Original compiled-map gameplay remains covered separately by `run_eud_maps96.py`.

Primary references:

- [Sprites.dat image index](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/Sprites.dat-ImageIndex.md), [offset inventory](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/api.json), and the corresponding Sprites.dat/Images.dat entries.
- [Teippi native ImageType/SpriteType accessors](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/dat.h), including byte/bit semantics and distinct DrawFunc/Remapping DAT fields.
- [Teippi native image initialization](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/image.cpp).
- The user's uploaded retail 1.16.1 executable, decoded locally for the specific address checks above; no executable bytes are added to the source package.
