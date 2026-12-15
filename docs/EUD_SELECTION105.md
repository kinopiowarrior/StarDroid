# Classic SelectionCircle image drawing — test105

The software image renderer now handles drawing function 13, the classic SelectionCircle function. An authored Images.dat change can select this function for any ordinary image; it is not limited to the host's selection UI or a particular map.

The renderer uses the existing, caller-supplied `game/tselect.pcx`: three rows of eight palette entries. The low byte of coloringData selects the row. Source pixel indices 1–8 use that row; indices 9–15 retain the current sprite owner's remaining team palette; other literal pixels retain their indices. RLE transparency still leaves the background unchanged. The high coloringData bytes do not participate in selection.

Both classic horizontal orientations dispatch to the same **nonflipped** pixel function. Image placement and clipping still use the real image flag and GRP header. The implementation preserves that distinction. It uses a local remapping callback, so drawing does not temporarily change shared palettes or simulation state.

Selectors 0–2 are backed by the actual 24-byte asset. Other low-byte selectors remain explicit unsupported reads into adjacent retail process memory. This patch adds no arbitrary memory or graphics-layout emulation, save fields, assets or new callback system.

## Evidence and validation

The pinned retail executable is inspected, never executed. `tests/inspect_selection105.py` checks 14 byte witnesses: the two dispatch entries, selector width, both row loads, temporary palette replacement and restoration, literal/repeated/transparent RLE consumers, and the 24-byte named PCX load. The remap base `0x50CDC1` and replacement at `0x50CDC2` establish the inclusive 1–8 mapping. The source names function 13 `SelectionCircle` in [neivv/teippi image.h](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/image.h).

`tests/run_selection105.py` exercises an independent raster oracle using the actual imported palettes, all 256 source pixels, all three rows, team-color overlap, literal/repeated/transparent spans, asymmetric flipped geometry, clipping at all edges, guard bytes and renderer immutability. It also checks live image parameter/pixel restoration, a new original CC0 trigger-authored Images.dat fixture, saved continuation, and replay under Classic/Modern interfaces and two viewers/turn timings. Its fresh report is `validation/selection105.json`; static evidence is `validation/selection-retail105.json`.

The motivating original Random Hero probe reached a first draw at frame 240 with image 233, drawing function 13, selector 0, flags 17 and frame 0 of a two-frame GRP. That is a diagnosed consumer boundary, not a complete map playthrough. Final original-map results belong to the independent corpus report.
