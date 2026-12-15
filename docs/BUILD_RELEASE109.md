# Building and sealing test109

Delivered test108 is the immutable baseline. All 109 retained maps (28 original
maps and 81 regression fixtures), 1,144 historical test files and 2,004 historical
validation files remain byte-identical. Seven unchanged user-provided original
maps and five positive CC0 mechanism fixtures make the planned pack 121 maps
(35 originals and 86 regressions). Every new fixture has current native evidence. Original-map inclusion and a
completed diagnostic assessment do not imply compatibility.

Android, replay and Nearby identifiers are 109. Room78 rejects the previous
Room77 simulation. Save schema19 adds the per-match EUD option mask, recovery
count, last recovery kind, last recovery address and repulse allocation layout.
Option bit0 enables bounded error recovery; bit1 selects expanded wireframe
layout. Both are off by default. Valid older saves restore those option and
diagnostic fields to zero and retain the old repulse layout0. Fresh games use
layout1; migrated layout0 pointers remain valid.

Schema19 also retains the shield construction rate of free unit slots; older
saves default that previously unsaved field to zero. The current migration gate
uses 21 independently exported saves from builds 102–108 and verifies actual
continuation under the candidate, without comparing old and new protocol hashes.

The exact required current reports, seven original-map provenance entries,
positive regression fixtures and limitations are declared in
`tests/release_plan109.json`. The complete test105 corpus remains historical.
Strict execution, recovery continuation and diagnostic integrity must remain
separate in receipts and documentation. Keys Movement and Bounce Ball are
retained without new implementation work in this release, as requested.

The release sequence is:

1. Integrate production changes, freeze the source, and finalize the plan's
   exact targeted scope and limitations. Keep historical runners unchanged;
   add new109 runners for current checks.
2. Run the current feature, original-map assessment, protocol, genuine-save,
   retained UMS, popup and detection gates. Bind actual source, input and binary
   hashes. The detection run includes every map planned for the final pack.
3. Run `python3 scripts/verify_reproduction109.py` to independently reconstruct
   the pinned upstream source and ordered patches without modifying production.
4. Rebuild both Android ABIs, resources, Java and D8 with the pinned toolchains.
   The private build wrapper may prepare an unsigned candidate first. Sign only
   after all required current reports, source reconstruction, the release plan
   and original-map admission checks pass against the frozen sources.
5. Verify the actual APK's delivered108 signing identity, application/version,
   minimum SDK26, target SDK35, ARM64/x86-64 payloads and 16 KiB alignment. Compare
   APK native libraries with the freshly rebuilt source-delivery libraries.
6. Finalize release prose and checklist; run `python3 scripts/seal_release109.py`,
   `python3 scripts/package_test109.py --check-only`, then
   `python3 scripts/package_test109.py`.
7. Run `python3 scripts/verify_artifacts109.py` against the actual delivery ZIPs.
   Reconstruct the engine independently and verify all retained maps, test
   runners, validation evidence, new-map provenance and archive inventories.

The scripts reject draft plans, stale receipts, source changes, repeated or
modified original payloads, invalid provenance and private material. Each new
original keeps its uploaded bytes, attachment identity and embedded author
information. Only authored regression fixtures receive the CC0 designation.
SDKs, original game archives/executables, private signing inputs, external map
archives and temporary build files stay outside source delivery.

The signer remains outside the source tree; the external build wrapper reads
private signing values through environment variables. Its secrets are never
included in the delivered source. The checked-in Android build/package scripts
remain reusable with the caller's own toolchain and signing configuration.

All 14 declared current reports pass with their distinct scopes. The uploaded
matrix is completed assessment evidence, not an all-map compatibility pass;
UnderTower additionally requires positive six-context menu/tutorial/group
acceptance. The two static-reference reports remain labeled static evidence.
The source reconstruction compares all 486 engine files and two wrappers using
the pinned upstream archive, preparation scripts and 150-patch input inventory. Migration covers 21 genuine older saves and 7,560 actual
continuation frames, including current-schema dormant-unit and repulse-layout
roundtrips. Host validation does not establish physical Android behavior,
two-phone radio behavior or complete winning playthroughs of community maps.

The signed APK contains freshly rebuilt ARM64 and x86-64 libraries, retains the
delivered108 certificate, and passes the actual application/version/SDK manifest
and 16 KiB alignment checks. `validation/android-build109.json` binds all 14
current report hashes, the final release plan and source-reconstruction receipt
at signing. Final archive verification is performed separately against the
actual ZIP bytes by both delivery auditors.
