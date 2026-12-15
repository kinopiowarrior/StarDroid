# Build 93 community-map regression

The final combined build reruns the same 40 randomly selected scmscx.com archives used in build 92. Every original archive matches its recorded SHA-256. The corpus keeps authored human slots occupied by idle peers and gives each map a 6,000-frame ceiling. No map bytes or triggers are rewritten for these checks.

| Classification | Build 92 | Build 93 |
| --- | ---: | ---: |
| Bounded simulation/render smoke pass | 31 | 33 |
| Explicit unsupported EUD-memory rejection | 4 | 4 |
| Explicit unsupported extended-player rejection | 3 | 3 |
| Unresolved engine gap in this run | 2 | 0 |

SpecialForces Kerri World 1 (`HyhjDjrt`) and MP2 (`7y6htx6D`) now reach 6,000 frames without an AI error and verify save continuation. Their former missing-AI-command failures are resolved in this bounded run. Longer 24,000-frame checks are recorded separately in [the AI guide](UMS_AI93.md).

Of the 33 runnable maps, 24 reach the full frame ceiling and nine reach a scenario outcome earlier. Thirty-two verify save continuation; the remaining map ends before the checkpoint. The map `TGqj37Ys` now reaches Defeat at frame 5,687, whereas the build-92 idle-player run reached 6,000 without an outcome. It has no reported AI error and its save continuation matches. This is a changed scenario outcome, not a claim of identical old-build behavior or a completed winning playthrough.

EUD compatibility remains deferred. The four EUD cases (`r3h3hgy5`, `xk9hpy5k`, `dDzjhH8B`, `97RxyDYs`) retain their exact admission errors. The three extended-player cases (`G4Dqc2dr`, `3zsxYgH3`, `zhDrgBd7`) retain their exact owner-validation errors. These seven rejections are not counted as runnable maps. The raw runner correctly exits nonzero for those rejected inputs; the classification report verifies their expected rejection separately and records no remaining engine gap in this sample.

The run verifies unchanged sources, executable bytes and original archives. See [the classified report](../validation/ums-corpus93.json), [raw results](../validation/ums-corpus93-raw.json), [source manifest](../tests/ums_corpus92_sources.json), and [original selection methodology](UMS_CORPUS92.md).

The project has tested 95 distinct downloaded community maps across the earlier batches; this build reruns 40 of them rather than claiming 40 additional downloads. The separately supplied Lurker Defense map and command-driven progression samples have their own reports. Downloaded corpus bytes and original game archives remain outside the source and APK. The existing five bundled UMS test maps and Weave remain unchanged.

These are host simulation, rendering and save checks. They do not establish full human playthrough compatibility, physical Android behavior, or EUD support.
