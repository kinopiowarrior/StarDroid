# Simulation and interface checks

Prepare the engine, then run the two commands below from the developer source root.

```sh
python3 scripts/prepare_native.py
python3 tests/check_contracts198.py --self-test
```

The fast tier compares synchronized C++ source with a reviewed list of operations that can introduce nondeterminism. It covers wall-clock calls, floating-point operations, unseeded random APIs, and hash-container declarations and traversal. The scan follows common local hash-container aliases. It is a source check with limited alias analysis. Save/resume and replay comparisons exercise actual simulation behavior.

The second listing records both sides of JNI declarations, Android and network command layouts, protocol constants, replay version admission and the ordered native save codec. It also preserves existing native exports. The test changes representative signatures, wire constants, fields and opcodes in a temporary copy and confirms the differences are reported.

For an intentional interface change, review the changed lines, decide whether the save schema or protocol version needs updating, then run `python3 tests/check_contracts198.py --update-reviewed-baselines`. Commit the resulting differences with the implementation and verify a genuine prior save or recording. The baseline never updates during the normal fast tier.
