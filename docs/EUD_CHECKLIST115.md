# StarDroid test115 checklist

Continues the delivered test114 source. Current validation is listed in `tests/release_plan115.json`; earlier evidence remains historical.

## Reported bugs addressed

- [x] Terran native skirmish AI sends available late-game forces into attacks instead of leaving units outside the imported script's wave composition idle indefinitely.
- [x] Surviving attackers recover from stale or blocked destinations. Separate towns cannot reserve the same attackers twice. Home defense, active combat, casting and transport jobs remain protected.
- [x] Detached effects such as High Templar afterimages obey current fog visibility. Intentional observer/reveal views, shared vision, cloaking, doodads and remembered buildings remain supported.

## Compatibility

Native Easy, Normal and Hard AI receive the attack fixes. Campaign, UMS and Original AI retain their authored policies.

Save schema 22 remains supported, including genuine test114 saves. Loaded matches use the corrected AI after restoring their saved state. Replay engine 115 and multiplayer version guards prevent mixing different simulations. Older StarDroid replays require their original build; multiplayer participants must all update.

The previous map filters, List/Match/EUD popups, campaign command restrictions, multiplayer navigation, SCV repair/construction, Lurker unburrow, HUD shielding, text layout, zoom lock and complete-prerequisite fixes remain.

EUD decoding and per-map wireframe/timing/error options remain unchanged. The test111 community maps remain unchanged. Keys Movement, Bounce Ball, arbitrary Windows/DLL execution and the previously documented EUD limits remain outside this cycle.

## Test boundaries

Focused regressions and long native team simulations verify the reported AI failure modes. Actual native sprite output verifies fog rendering. Save/replay/network checks are performed in host harnesses. The reporter's exact match files were not supplied. Physical Android, live two-phone radio and complete community/campaign playthrough tests are not claimed.
