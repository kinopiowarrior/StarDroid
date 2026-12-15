# EUD build 96 state and text tables

Schema 9 saves preserve canonical per-player text buffers and roster names, wireframe frame-header edits, stat text table edits/relocation, AI script pointers/edits, and the expansion engine's unused legacy location storage. Ordinary schemas 1–8 remain readable; schema 8 EUD saves migrate new fields to their original defaults and recover names from the snapshot's recorded roster. Independent unchanged-build 95 exporters exercise ordinary and EUD snapshots and compare 240 simulation frames after restore.

New fields participate in the multiplayer simulation hash. Text buffers use packed bytes instead of expanding every byte into an eight-byte scalar; their per-line expiry deadlines also survive rewind and advance through simulation time. Sparse virtual memory words are serialized in address order with duplicate-key and size checks. Candidate restore validates addresses, table contents and allocation bounds before replacing the live game. Its asset loader and original AI scripts are copied from the running game's immutable baseline; future mutable UI caches are not reused.

Schema 9 also stores the native AI's ordered player-wide defence compositions and per-town legacy/guard floors. Older flat defence targets migrate into floors without guessing their lost category history; see `AI_DEFENCE96.md` for behavior and validation limits.

For EUD saves, schema 9 additionally identifies imported wireframe GRPs, stat_txt.tbl, network.tbl, the tileset's raw VX4/VR4 bytes, and every original sprite/image DAT field. These files can affect EUD execution. Sprite/image overlays use stable per-map tables; saved references retain their original table order without exposing host addresses or changing global templates. Schema 8 keeps its exact prior asset signature so an ordinary upgrade does not invalidate existing saves. Multiplayer startup already identifies all three original game archives.

## stat_txt.tbl

The classic pointer at 0x006D5A30 refers to a canonical virtual table at 0x73000000. Initial bytes come from the user's imported `rez/stat_txt.tbl`. Maps may edit its words or redirect the pointer to a bounded table in their compiled STR/TRIG memory. Relocated tables cannot alias replacement object pools. Native unit, technology and upgrade labels read the current table and refresh immediately; map-specific unit names retain their existing precedence.

eudplib's `_f_initstattext` copies complete custom tables, including aligned strings, into the original stat text pointer. Those replacements can be larger than the original imported file. StarDroid therefore grows only this owned virtual allocation to the highest authored write, up to 1 MiB. Newly allocated bytes are canonical zeros. It does not expose or emulate adjacent process heap memory. The extent and sparse edits are saved and hashed; the imported original stays unchanged.

The table has 16-bit count/offset fields. Reads stay within the imported or authored allocation, labels require a NUL terminator, and each displayed label is limited to 65,536 bytes. Validation sorts referenced offsets and scans once for their nearest terminators, preventing duplicate offsets from causing unbounded work. HUD row/column controls in labels become spaces. Invalid pointers, offsets, allocations and oversized labels fail explicitly.

Primary references:

- [euddraft dataDumper stat text handling](https://github.com/armoha/euddraft/blob/main/pluginLoader.py)
- [eudplib table addressing, replacement and aligned copy](https://github.com/armoha/eudplib/blob/main/src/eudplib/string/tblprint.py)

Validation: `tests/run_eud_save96.py`. Tests include actual native name refresh, larger-table replacement, STR relocation, raw technology bytes, hash sensitivity, rewind, malformed table rejection, framezero native error preservation, and retained build 95 EUD save/replay coverage. Automated host checks are not physical Android tests or complete map playthroughs.
