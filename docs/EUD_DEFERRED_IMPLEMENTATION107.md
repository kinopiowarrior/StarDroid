# EUD work retained for later implementation

The current target is useful, shared compatibility with classic EUD maps.
Original maps and their triggers stay unchanged. A smaller implementation can
still be admitted when a map demonstrates a missing shared engine behavior.
An unresolved map is not automatically outside this target.

## Unresolved cases needing better reference evidence

| Case | What is established | Evidence needed before an implementation |
| --- | --- | --- |
| Keys Movement, obstructed multiplayer W | Input reaches the original triggers. The civilian stops at x=239, the mobile grid selects its center, and the map overwrites an ordinary upward order. The inspected classic local rules agree with those steps. | Run the exact map, roster and input schedule in the expected original client. Find the first differing position, placement, selection or trigger state. A shared correction must make the original W branch move upward and retain save/replay behavior. |
| Bounce Ball | An authored size shrink leaves a stationary preplaced unit's cached search bounds larger than its live dimensions. Placement encounters it and computes a zero skip. The inspected classic consumers allow this combination. | Establish a successful run of this exact map in its expected client and capture the size write, cached bounds and placement result. Change a shared consumer only when a concrete divergence is shown. |
| Universe | The original wireframe probe leaves a guard clear, then the payload supplies an out-of-range Current Player value to Wait. Its classic destination overlaps unrelated unit state. | Identify the expected client/layout and the intended successful guard branch using original source or a successful reference run. This is not yet proof that a specific 64-bit layout is required. |

The [Keys capture specification](EUD_KEYS_DEFERRED107.md) and
[Bounce placement investigation](EUD_BOUNCE107.md) give exact states and acceptance
criteria. The [retained Universe diagnosis](EUD_UNIVERSE106.md)
records the inspected payload. Static instruction agreement and a passing
diagnostic are not successful map playthroughs.

## Larger work outside this implementation cycle

| Future feature | Why it is separate work | Minimum implementation and acceptance evidence |
| --- | --- | --- |
| Newer graphics/client memory layouts | They can change pointer widths, tables, resources and consumers throughout the compatibility layer. | Identify a specific supported layout, add explicit translation and actual rendering consumers, and validate several unchanged maps with save/replay behavior. |
| Independent per-client EUD execution | Some local-input programs need separate virtual state for each human client, while the simulation must remain synchronized. | Define local versus synchronized memory and events, then verify two independently controlled viewpoints, reconnect, save and replay. |
| Arbitrary custom dialogs and native callbacks | A memory write alone does not create the expected native control or execute its callback. | Define a bounded dialog/control API, input dispatch and lifecycle, with original-map interaction tests. |
| Unrestricted graphics and allocation edits | External pixel pointers, undeclared frames, object free lists and recursive creation need coherent ownership and lifetime rules. | Start with a demonstrated missing consumer, model its lifetime, and test actual graphics/gameplay plus restored state. Do not claim support from stored bytes alone. |
| Windows machine code and DLL execution | This requires a separate execution environment and operating-system interfaces. | Specify the instruction/ABI/system-call target and isolate it from the portable engine; evaluate value using a representative map set before implementation. |
| Optional map repair | Some authored algorithms may fail in the original game too. Repairing those algorithms changes the map rather than reproducing its client. | Offer an explicit separate repair workflow with original and repaired map identity, documented changes and independent acceptance tests. |

Raw terrain writes currently update live terrain and local queries; they do not
automatically rebuild the separate path-region graph. A future rebuild API must
be tied to demonstrated client behavior or an explicit new feature, rather than
silently changing the meaning of all terrain writes.

## Validation still needed

Complete winning playthroughs, physical Android controls and multi-phone radio
testing remain open. Host rendering and simulated network tests do not close
those items. Historical test105 corpus results and test106 map traces keep their
original scope and are not relabeled as fresh test107 results.

The detailed [retained compatibility limits](EUD_NEXT_GAPS106.md), including
bounded animation, graphics, structural memory and camera behavior, remain
applicable. Test107 changes where map-text language is selected, rather than
expanding those native engine limits.
