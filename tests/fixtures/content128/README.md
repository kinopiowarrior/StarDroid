# Import test data

The [fixture generator](../../create_content_import128.py) creates synthetic archives from seeded bytes and short strings. These are for the import tests only. The Android build and rendering tests do not need them.

From the repository root, generate the full set with compatible RAR 4 and RAR 5 writers installed locally. See [provenance](provenance.json) for the original tool versions.

```sh
python3 tests/create_content_import128.py --output tests/fixtures/content128 \
  --rar4 /path/to/rar4-writer --rar5 /path/to/rar5-writer
```

Omit both writer options for the MPQ and ZIP subset. The generator updates `cases.json` to list the cases it produced. Keep your own game files outside this directory.
