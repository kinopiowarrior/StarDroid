# Expansion defense in test117

The screenshot report described newly built skirmish expansions receiving no
army response. The native legacy response only recruited within 1024 pixels of
the victim, kept a single alert per owner, required an active main town, and
recognized offensive reservations only in the main town. A distant new base
could therefore be attacked while idle reserves remained at home.

Easy, Normal and Hard now inspect visible, attack-capable enemies within 640
pixels of the player's live grounded buildings every normal AI management tick.
Unfinished buildings participate immediately; no registered or completed town
is required. This includes Terran, Zerg and Protoss construction sites. A unit
behind fog, an ally, a dead unit, or a unit unable to attack the building does
not create a threat. The existing nearby-defense option remains authoritative.

Responses use nearest reachable idle combat reserves without the old home-base
distance cutoff. Weapon capability is checked for each target. Threat strength
sizes the response, with an owner-wide limit of twelve reserved defenders and
an initial pass for separated threatened sites before reinforcing a large
raid. Existing fights and healthy defensive advances contribute strength
without restarting their orders, including non-interruptible firing animations.

Offensive waves from every town, transport jobs, guards, workers, explicit
queues, casts, burrowed units and active support orders are preserved. Existing
regional records retain distinct defender reservations, so subsequent army
launches cannot claim the same units. Multiple threats in one terrain region
share a reservation pool rather than creating duplicate region keys. Dead,
captured, loaded or reassigned units are released; destroyed/captured bases and
expired quiet incidents release their records. Production already paid for in
an older save retains its real native queue; this response does not grant free
units or invent authored defense compositions.

Campaign, UMS and Original AI keep their prior defense path. The native policy
does not set the authored-composition flag. Save schema22 is unchanged: the
validator explicitly accepts native regional reservations only while the saved
policy is custom skirmish. Network hashing already includes those records.

## Reproduction and validation

`tests/run_expansion117.py` builds `tests/native_expansion117.cpp` against the
real native runtime and caller-owned MPQs. It generates the existing CC0
connected-terrain fixture, records source/input/binary hashes, and rejects
changed or stale build inputs. The optional `--baseline-root` uses the same
engine with the exact delivered116 `campaign_ai.h` and `campaign_defence97.h`
as an isolated negative control. This is a defense-policy comparison, not an
entire-engine or retail-parity comparison. Cross-version observations inspect
actual attack orders aimed at the raid, independently of the new policy's
reservation bookkeeping.

The fixture covers all three races at all three native difficulties, remote
unfinished expansions beyond the legacy radius, inactive-main/pending-town
behavior, simultaneous distant raids, unique reservations and bounded sizing,
preservation of healthy orders and transport jobs, visibility and reachability,
air versus ground weapons, ownership and quiet-incident cleanup, exact save and
hash continuation, and a 900-frame raid using the real scheduler, pathing and
weapon damage. It also checks firing-animation strength and a large first raid
competing for reserves with another distant expansion.

These are controlled engine scenarios. They do not establish that every map,
army composition or long skirmish now has optimal strategic defense. This is a
bounded native response policy, not a claim to duplicate the original game's
regional AI or to solve attacks when no usable reserves or routes exist.

The final paired gate passed: candidate117 completed 362 checks and repaired all
11 targeted cases; the exact116-header negative control completed its checks
with zero repaired cases. Source, caller-owned inputs and binary hashes are
recorded in `validation/expansion117.json`; sources and inputs stayed unchanged
through the paired run.
