# StarDroid 1.9.68 • build 249

Normal Android release for ARM64 and x86-64. The room and Nearby builds are 249. Save schema 64 stores the animation register separately from the displayed frame. Earlier saves and app recordings keep their earlier rules.

## Changes

- Visible burrow marks now use the revealed draw mode for Zerglings, Hydralisks, Drones, Defilers, Infested Terrans and Lurkers. The viewer still needs detection to see an enemy underground.
- Spider Mines wait for the detection pass before showing the revealed mark. This covers a mine that begins emerging on the same tick it finishes burying itself.
- Cloaking, steady cloak and decloaking select their display modes for the local viewer. The owner and a detector get the revealed variant. The existing fog and attack checks remain in force.
- The Infested Terran follows the timing, facing, return to idle and 16-bit pose requests of the original empty attack entry. When it requests a frame outside the file, the renderer retains the last safe base with the current facing. A shadow checks its own frame table. Unsafe requests are never used as image indices.

## Measurements

All 253 previously differing cases now agree on their active image lists. The original inventory of 1,362 cases covers 277,282 ticks. On Weave, 49 renderer checks agree with the revealed-mode comparison pass. The old and new native crops at frame 98 differ by 118 Hydralisk pixels, 301 Lurker pixels and 66 Spider Mine pixels.

Across ten groups there are 10,197 controlled sequences and 1,860,645 ticks. The PC side executes original 1.16.1 x86 simulation routines from controlled initial states. Of these cases, 8,470 match on all measured fields and 1,622 agree on the gameplay fields and live image lists but differ on the primary-image record after detachment. The report retains the raw hashes. None of these checks establishes Windows screen or audio parity.

In a separate replay check all 422 regenerated native series match build 248. Compared with retained SC4J-SCR desktop measurements, 411 of 412 complete replays match. Ten more agree through the first pause or restart where the desktop reference stops. Supplemental runs that skip these commands add 126,227 frames. They are separate from the 12,921,557 ordinary frames.

The single differing frame remains 6,004 in Fighting Spirit 1.4, replay r3f5d3ad4a. The native canceled Refinery record uses a bounded identifier of 158. The desktop simulator uses 228. The recording samples 6,000 and 6,024 and cannot establish this intermediate identity. The native table has 228 entries numbered 0 through 227.

## New finding left open

In 105 cases the approach to a sieged tank first differs in the movement destination. These include 55 standard Siege Tank cases and 50 involving the campaign variant. Of the 105, 87 use an actual Attack Move command and 18 begin with a seeded approach order. All 105 produce identical measured traces on 1.9.67 and 1.9.68. The test mix deliberately stresses the affected situation and does not estimate its prevalence in matches.

In 58 the measured unit positions still agree. In 47 the route changes. Of those 47, 40 show a health difference, 39 show different random state, and 37 have a change in primary order. Effects overlap. The first visible split in the two-Drone command case is three vertical pixels at tick 38. In the SCV case, the tank finishes tick 147 at 130 HP on StarDroid and 142 HP on the PC reference. Paired idle controls agree. The traces establish where the results first differ. The precise pathfinding branch remains unconfirmed.

See tests/compare249/README.md for reproduction. No phone, live network or full Windows session was tested. This pass makes no strategic AI or UMS/EUD changes.
