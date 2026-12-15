# Protected-map text in test106

This work fixes general string consumers using unchanged original maps. It does
not replace authored text, rewrite maps, or synthesize glyphs. The new Single
Dark Defense upload is byte-identical to the previously tested original
`H2Gp9yz6-EUD Single Dark Defense.scx` (SHA-256
`0d9161c4ff25fd6a6e85fc4455518af43ff9be72be4b82b8853eb8dcecf5d60d`).
Earlier bounded gameplay checks did not assert text visibility adequately.

## Incomplete duplicate string sections

Single Dark Defense has a 25,851-byte STR table followed by a one-byte STR
protection section. The native decoded string list already ignored a section
that could not contain its two-byte header, but the EUD backing bytes were
replaced before that check. The original string 102 decoded to 315 bytes while
its live EUD lookup returned an empty string. Java independently selected the
last STR section, leaving briefing text empty too.

The corrected consumers retain the last header-complete table of the selected
type. A classic STR needs two header bytes; STRx needs four. They preserve the
existing version-dependent STRx precedence. A complete zero-count table still
clears earlier strings. A declared count larger than the available offset
table remains bounded by available bytes; three original protected maps rely
on that existing behavior. Invalid offsets do not resurrect an older table.

Java scenario text and map metadata use the same selection rule, covering
briefing messages, objectives, map descriptions and force labels. Raw section
inventory remains unchanged.

## Classic string operand widths

Korean Zombie Invasion and Bounce Ball contain classic text references such as
`0xFFFF210E`. Reading the entire DWORD as a string number rejects a valid
low-WORD reference. Static inspection of the caller-owned 1.16.1 executable
establishes the actual consumer widths:

| Consumer | Reference | Behavior |
| --- | --- | --- |
| Briefing Display Text | `0x427F1C` | Reads action+4 as a WORD. |
| Briefing Transmission | `0x428140` | Reads action+4 as a WORD. |
| Briefing Play Sound | `0x427FD1` | Reads action+8 as a WORD after a DWORD nonzero guard. |
| Gameplay Display Text | `0x4C57AE` | Reads action+4 as a WORD. |
| Gameplay Transmission | `0x4C79B7` | Reads action+4 as a WORD. |
| Gameplay Play Sound | `0x4C7811` | Reads action+8 as a WORD. |
| Briefing/gameplay Objectives | `0x427EC0`, `0x4C51B0` | Stores the complete DWORD. |
| Objective presentation | `0x46CD75`, `0x4C9F3A` | Consumes the stored low WORD. |
| Shared classic string lookup | `0x4BD0C0` | Uses a 16-bit ID and 16-bit string offset. |

The native and Java lookups normalize classic IDs at consumption. Trigger
bytes, objective memory and saved action values retain all 32 bits. Extended
STRx IDs retain their full width. This is not a blanket mask on action operands.
The reference checker pins 15 executable spans, including both dispatch tables;
it reads bytes without executing or distributing the original client.

## Java event transport

The native event stream emits text and sound IDs as unsigned decimal DWORDs.
Java's previous signed parser rejected padded values above `0x7FFFFFFF` and
dropped their entire events. The parser must preserve those DWORD bits before
the appropriate table lookup. Objective status uses a separate signed format,
which retains its signed parser. Nonzero padded sound/objective IDs must reach
their consumer rather than being discarded as negative.

## Legacy Korean map text

Fourteen of the 28 original maps contain statically referenced text that fails
strict UTF-8 decoding but decodes as CP949 Korean. This includes Single Dark
Defense string 129 and Korean punctuation in its otherwise English startup messages.
Inferring an encoding from arbitrary byte pairs would also risk changing valid
Western or Russian map text, so this update adds an explicit choice:
**App Options → Custom map text language → 한국어 (Korean)**.

The default keeps the installed archive encoding. Valid UTF-8 remains first
priority in every mode, including mixed UTF-8/CP949 maps. The selected legacy
encoding applies to custom-map briefings, runtime rows, metadata and authored
player labels. Newly decoded content in resumed custom matches and custom-map replay playback
uses the current local preference. Existing saved Unicode dialogue retains its
stored characters; replay-browser metadata retains its previous decoding. The
preference is presentation-only and does not enter simulation or network data.
Campaign text and native archive glyph selection keep their existing
archive-language behavior. Existing system-font rendering
handles characters absent from the imported classic font; no glyph assets or
substitute text are invented.

## Saves and multiplayer

Save schema 18 remains unchanged. A test105 save containing the erroneous
collapsed string allocation cannot reconstruct all previously omitted text
state. The strict allocation and hash checks remain in force; affected old
saves require a fresh match. Current saves and unaffected older saves retain
their normal validation and continuation rules.

Room protocol 76 rejects test105 Room 75 peers before gameplay. Nearby and replay
engine build 106 similarly separate incompatible builds. Corrected live string
memory can affect canonical state even when a change appears to concern text.

## Validation status

All 11 required current-source reports pass. The focused native text gate has
559 checks across 14 table cases, real PCM and mixer behavior, save/replay and
viewpoint consistency. Java presentation passes 528 parser, 2,757 UI/pixel and 26
charset checks, including actual authored Hangul and the final briefing credit
before its five-second expiry. The 15-span classic reference check is static.

Single Dark Defense passes all four Classic/Modern × solo/multiplayer profiles.
Each uses normal start and wave controls, observes all 171 original first-wave
SCV spawns, and checks 1,800 live/replay frames plus 480 saved-continuation frames.
Two omitted-input controls verify that the authored start/wave follows the
corresponding normal input. Its Insert price list is also observed.

Separate retained gates cover ordinary UMS victory/defeat/cooperation, audio,
mixed-version multiplayer rejection and 12 genuine older saves. The old collapsed
Single Dark checkpoint is rejected without changing the running world; an
unaffected test105 checkpoint restores. Static inspection and host rendering do
not constitute physical Android testing or a complete winning playthrough.
