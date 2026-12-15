# Bounce Ball renderer boundary — test102

The unchanged original **EUD Bounce Ball II 0.8** now advances past the resource
HUD pointer. The final Classic run still stops at frame 2 on a write to
`0x006CEFF8`, trigger `0x109565D0`, player 8. The map remains unsupported; the
working HUD and recovered audio do not establish a playable map.

The pinned [Teippi `src/offsets.h`, lines 197–203](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets.h#L197-L203)
declares `game_screen` at `0x006CEFF0`, then `screen_redraw_tiles` at
`0x006CEFF8` as a byte array of `0x28 * 0x1e` entries: 40 × 30, or 1,200 bytes.
This identifies renderer invalidation state as the next investigation target.
The declaration alone does not prove its complete access rules or side effects.

Pinned source identity:

- Repository commit: `05c006c2f74ad11285c39d37135aed03d1fb8806`
- Git blob: `b2e03638be3fdb11fa40043370e8f5c2fddf7d6b`
- SHA-256: `26f0478368dedeeeb8557dc255bf77963594c2aba1b43909c173c3532705f94f`
- Size: 27,945 bytes

`validation/eud-bounce-redraw102.json` binds those exact source lines to the
original map hash, final native binary, failed run and log. The full profile is
recorded in `validation/eud-corpus102.json`. The reusable inspector is
`tests/inspect_bounce_redraw102.py`.

The next implementation should trace the original writes and actual rendering
consumers, then provide bounded presentation state with native invalidation
effects. Save/replay ownership and viewer-local behavior need explicit tests.
No production code, map bytes, or acceptance result was changed for this
diagnostic; the current write remains a visible compatibility boundary.
