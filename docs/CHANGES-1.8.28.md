# StarDroid 1.8.28

- Active archive imports use app-private, non-backed-up working storage instead
  of Android's evictable cache. This covers game data, Remastered installations,
  maps, and replay archives.
- Storage failures identify missing folders, full storage, quotas, permissions,
  and other operating-system errors. A zero free-space result is no longer
  treated as unlimited space. RAR error paths are bounded and safely escaped.
- Abandoned import work is cleaned without touching saves or unrelated cache
  files. Cancellation and failed extraction still discard temporary work.

The previous RAR folder error can be reproduced by deleting its cache-backed
working directory during extraction. The new working location prevents that
cache-eviction failure. The screenshot alone cannot prove which storage error
occurred on the reported device; the new diagnostics preserve that distinction.
The exact reported RAR archive was not supplied for testing.

## Cliff investigation

The original Brood War Protoss mission 5 data confirms the pictured walkway is
above the nearby bunker: height 2 versus height 1. StarCraft permits uphill
attacks when the target is revealed and in range, with reduced accuracy.
Bunker occupants have additional range. A cliff is not a projectile barrier.

See `CLIFF-COMBAT170.md` and the current validation reports for the exact map
locations and tested sight/range/damage behavior. No battle rules or rendering
code were changed for this investigation.

## Updating

This is app version 1.8.28, version code 170. The signing certificate is unchanged,
so it installs over the existing app. Retry the same RAR after updating; an
already working game-data installation does not need to be imported again.
Replay/network engine 169 and save schema 27 are unchanged.
