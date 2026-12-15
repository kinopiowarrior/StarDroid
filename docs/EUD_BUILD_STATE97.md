# Hidden and disabled build buttons

Custom build buttons and worker build-menu callbacks now distinguish a hidden command from a visible command whose requirements are missing. For example, missing an Armory leaves Goliath training visible but disabled; lifting its Factory hides the command. The production command still goes through the existing native action checks.

The UI helper follows the verified 1.16.1 `CanBuildUnit` interpreter at `0x0046E1C0`, including sequential OR groups, producer alternatives, immediate failure returns, completion/ownership/availability gates, and the separate disabled/hidden results. It supports the actual build-interpreter opcode subset. Opcodes belonging to other DAT interpreters still fail explicitly when used in this build-menu path; no out-of-bounds retail unit-count access is reproduced.

`tests/inspect_build_state97.py` verifies all 37 dispatch entries and 13 return/dispatch instruction witnesses against the supplied executable without running it. `native_eud_build_state97.cpp` covers stock and authored prerequisites, producer alternatives, missing addons/research, grounded and busy producers, explicit hidden/disabled instructions, ordering of early returns and rejected unsupported opcodes. The existing simulation requirement tests remain independent.

```sh
python3 tests/inspect_build_state97.py --exe StarCraft.exe --output evidence.json
python3 tests/create_eud_requirements95.py --output-dir fixtures
python3 tests/run_eud_build_state97.py --data CORE --map fixtures/eud95-requirements.scx --out OUTPUT
```
