# Mutable archive search lists, test101

SCMLoader-style EUD programs can move an archive within the resource search
list. Test101 implements bounded virtual list links and connects their order to
real implicit resource opens. The same implementation handles any valid
permutation; it does not identify a map by name or replace its triggers.

Save candidates inherit only the immutable raw GRP, stat-text, terrain and
network-table baselines established by the live asset signature. A reordered
list can therefore serve new resources without making an existing overlay
validate against a replacement file. The fixture includes a valid conflicting
wireframe GRP and verifies both current-session and fresh-session restoration.

## Evidence and scope

The original Bounce Ball archive (SHA-256
`24daadfbf7c6f0464d3fda59f5af40ced250451dedefba8494ce4123a89fc7f2`) contains the
algorithm published in [TrigEditPlus SCMLoader](https://github.com/phu54321/TrigEditPlus/blob/f5c342421305f9eae5be7de718a43a317f075fed/Package/lua/scmloader.lua).
It reads aligned pointers by subtracting bits 31 through 2, restores each source,
then moves the archive at the list tail to the head. Its frame 2 condition,
scratch words, sentinel complement and splice operations match the original
map's decoded trigger bodies.

[MPQDraft's implementation documentation](https://github.com/milestone-dev/MPQDraft/blob/30d430753a66ddaccd0dae51d0ca5755147f70cf/MPQDraft/DLL/MPQDraftDLL.h)
establishes that implicit Storm opens search the archive list from the head,
and that explicit archive handles bypass this search.
[Its archive-opening code](https://github.com/milestone-dev/MPQDraft/blob/30d430753a66ddaccd0dae51d0ca5755147f70cf/MPQDraft/DLL/MPQDraftDLL.cpp)
uses higher priority archives to override game resources. This supports actual
resource selection, rather than merely exposing plausible pointer values.

The link representation agrees with pinned Storm
[TSLink](https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/list/TSLink.hpp)
and [TSList](https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/list/TSList.hpp).
No matching retail Storm.dll was available for independent disassembly. Its
other private archive fields, archive creation/closing routines, disk fallback
and numeric-priority insertion are not claimed as implemented. Modern StormLib
is useful for MPQ format references; its current archive object layout and
Squall's StormLib shim are not treated as proof of the retail memory layout.

These projects were inspected as behavior references, not copied into the
runtime. Squall carries the Unlicense; StormLib carries MIT terms; the inspected
MPQDraft files carry CDDL 1.0 notices. The pinned TrigEditPlus tree contains Lua
and Scintilla third-party notices but no located license for scmloader.lua, so
that file is not redistributed or reused as source. The fixture generator is
an independently written CC0 implementation of the documented operation.

## Virtual state and resource behavior

| Address | Meaning |
| --- | --- |
| `0x1505ADF8` | Zero link offset |
| `0x1505ADFC` | Terminator previous link / list tail |
| `0x1505AE00` | Terminator next pointer / list head |
| `0x30000000` | Map archive link |
| `0x30002000` | Patch archive link |
| `0x30002200` | Brood War archive link |
| `0x30002400` | StarCraft archive link |
| Each link+0 / +4 | Previous link / next node |

The registry represents the map and three game archives that the scenario host
actually opens. It does not fabricate arbitrary archives or expose host
pointers. Existing map header/hash/block metadata addresses retain their
original meaning. Other node fields remain unsupported.

The default list is Patch, Brood War, StarCraft, Map. Existing default loading
behavior remains unchanged. Once triggers install a different valid list,
implicit engine resource loads and native implicit asset reads follow its
head-first order. Explicit archive-index reads and explicit map sound reads
retain their selected source. Already opened/cached resources are not
retroactively reloaded; the order applies to subsequent resource opens.

Pointer arithmetic and partially completed splices live in a transaction. EUD
memory reads see those intermediate words, enabling authentic subtract/restore
algorithms. A resource open requires a complete valid graph. At the player
trigger boundary, the entire candidate graph is checked before it becomes
committed state. Foreign pointers, bad backlinks, cycles, missing members and
invalid terminators are rejected without changing the committed order.

The committed ten DWORD links are synchronized and saved. A canonical unchanged
state uses a false change flag and ten zero words; this preserves the old hash
projection when loading pre101 saves. Pending updates cannot be saved, and a
successful save restore clears any abandoned pending transaction.

Schema 14 asset identity also includes a streamed hash of the complete original
compressed archive. Changing resource payload bytes while retaining the same
CHK, header, tables and file lengths therefore rejects an incompatible save.
Schemas 1 through 13 retain their exact previous signature calculation.

## Self-contained replay resources

The 101 replay footer retains the original compressed map archive for EUD maps.
Before replacing the current game, admission checks its size, footer integrity,
separate full archive content hash, MPQ header/table identity and decoded CHK
equality. Resource-only corruption is rejected before replacing the live game
even when the outer footer checksum was repaired. Playback resource readers
borrow the replay's owned bytes, including through reload-based seeking. They
never use an unrelated map left in native slot 3.

Limits are 128 MiB for the complete replay, 64 MiB for its decoded CHK, 16 MiB for
actions, 16 MiB for archive metadata and 32 MiB for the original compressed archive.
The aggregate limit includes all footer/header overhead. EUD maps whose original
archive exceeds 32 MiB can still run; attempting to save their recording reports
the archive limit.

## Verification

`tests/create_eud_archive101.py` generates **Archive Search Regression**, 675
ordinary triggers implementing destructive pointer copies and the complete
tail-to-head splice, plus original synthetic resources. The native gate covers
all 24 archive permutations, collisions across four generated MPQs, actual
engine/native lookup callbacks, explicit-source stability, missing assets,
metadata identity, malformed graphs, synchronization hashes, save/restore,
owned-resource replay with the external map slot closed, checkpoint/reload
seeks, and atomic rejection of malformed or mismatching embedded archives.

Final pass counts and original-map progression belong to the validation
receipts; passing this generated fixture alone is not a claim that every EUD
extension used by Bounce Ball is supported. No Windows executable or DLL is
executed by these checks.
