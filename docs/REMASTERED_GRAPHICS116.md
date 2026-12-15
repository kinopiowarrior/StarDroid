# Remastered graphics assessment

Remastered graphics are feasible but need a separate graphics project. The current native renderer draws classic indexed GRP sprites and terrain on the CPU, converts the result to RGBA, and copies it to the Android display. The dormant replacement-image path does not provide an operational HD renderer.

A practical first milestone is HD2 terrain plus a small set of units, retaining classic rendering as a fallback. Full support needs CASC import, ANIM/DDS/terrain readers, frame and origin mapping, team colors, shadows and cloaking, a GPU renderer, texture caching, and Android memory/performance work. UI artwork, portraits and full-map validation follow. The gameplay simulation can remain. EUD maps that alter classic sprite/palette memory need an explicit compatibility path.

Full polished support is months-scale engineering work by estimate, not a delivery commitment. A small prototype is much less work. User-supplied Remastered assets are needed; classic MPQs do not contain the HD artwork. No HD implementation or asset bundling is part of test116.

Primary technical references inspected:

- https://github.com/neivv/animosity — Remastered animation/terrain formats, frame metadata, HD2 and classic GRP dependencies.
- https://github.com/ladislav-zezula/CascLib — CASC archive access.
- https://github.com/saintofidiocy/SCR-Graphics — experimental rendering reference, not audited or adopted.
