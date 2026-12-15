# Remaining EUD work after test103

This is still partial shared EUD support. The new implementations do not select
replacement behavior by map name or hash. Final103 corpus reports distinguish
unsupported operations, authored timing guards, unverified controls, and bounded
passing tests.

| Original map | Current evidence / next work |
|---|---|
| Bounce Ball | Passes the old screen-redraw write; reaches `0x0058D718`, the per-player remaining pause allowance table. Implement the corresponding pause rules before admitting those writes. |
| Binggeul Turret Defense | Passes the old immutable GRP bytes and32MiB save restriction. In Classic and Modern, multiplayer and solo runs reach an authored defeat at1888frames, reproduce save240→720 continuation and every replay frame, and match six1200-frame viewpoints. This is bounded compatibility evidence, not a winning playthrough. |
| Random Hero Defense | Modern passes the damage-factor table and reaches palette memory at `0x00669A40`. Its Classic guard remains separate. |
| Sniper Sanctuary | Still reaches unsupported `0x0059CC78`, before the CUnit array. Do not misclassify it as a unit field. |
| God Tower Defense4/5 | Modern passes sight12 and hallucination drawing. The generic movement test still does not establish the maps' authored controls. Classic timing guards remain. Actual control interaction and full gameplay need further testing. |
| Universe | The apparent64-bit wireframe/client guard remains provisional. This build retains the classic32-bit allocation layout; it does not falsify the detector or skip the failing Wait. |
| Keys Movement | Key input reaches the original triggers, but upward movement remains wrong. The investigation points toward placement/enumeration in its nine-unit grid; no specific cause or fix is yet proven. |

The graphics adapter covers the three classic wireframe GRPs. Arbitrary world
sprite pixel allocations, other client layouts, arbitrary custom dialogs/native
callbacks, and Windows machine-code/DLL execution remain unsupported.

Other unfinished areas include automatic movement-path rebuilding after terrain
changes, the complete capture-the-flag lifecycle, remaining animation/weapon
effect combinations and unit-allocation fields, some chat recipient modes, and
map-authored replay controls. Sight above32 is still rejected when consumed.

There is no defensible single completion percentage for all EUD programs.
Native subsystem checks and finite original-map runs are the measured evidence;
physical-phone testing and completed winning playthroughs are separate.
