# EUD defaults in test111

These settings select formats expected by map code. They are not quality levels.
Test111 keeps the existing defaults and saved choices, and makes the popup help
clearer in English, Russian, German, Spanish and French.

| Setting | Why it cannot safely replace every other choice |
| --- | --- |
| 64-bit wireframes | Untouched wireframes retain their original appearance, but EUD reads and writes see a different descriptor layout and pixel offsets. Classic EUD graphics code can read or edit the wrong bytes. |
| Korean text | Korean CP949 includes ASCII English. It does not decode every Western CP1252 or Russian CP1251 string correctly. Valid UTF-8 already takes priority in every text mode. |
| Modern timing | It changes the numbers read by EUD timing code. It does not increase frame rate or make simulation smoother. Maps must receive the timing format they were written for. |

New UMS matches still start with Classic 1.16.1 timing and classic wireframes.
The two shared settings remain remembered per map and are retained in saves and
replays. Existing saved matches do not silently change format. Ordinary non-UMS
matches receive neither setting.

Text language is a local custom-map preference. Choose Korean once to use it
for subsequent custom maps on that device, including maps written in ASCII
English. Choose another encoding for a Western or Russian legacy map when
needed. This preference does not change campaign archive decoding or gameplay.
The Automatic choice continues to follow the imported game files; it does not
claim to detect the language of every legacy map.

## Concrete compatibility checks

`tests/run_options_defaults111.py` runs 47 checks without original game assets:

- The unchanged production Java decoder preserves ASCII and valid multilingual
  UTF-8 under all three legacy choices. CP949 Korean decodes correctly when
  selected, while forcing that choice changes both a CP1252 accented/punctuation
  example and a CP1251 Cyrillic example. Explicit map overrides leave archive
  language unchanged.
- The actual production timing function returns **1** for Classic and **1000**
  for Modern at the default TR24/42 ms interval in both solo and network views.
  A trigger expecting either exact value distinguishes the profiles. TR8 gives
  the separately tested Classic **2** and Modern **2976** values. Legacy saved
  timing retains its old packet-count view.
- The unchanged production wireframe allocation code is compiled with small
  synthetic resources and an asset-loading adapter. A classic eight-byte frame
  stride reads frame-one geometry at offset 14. Under the expanded layout those
  bytes are the preceding descriptor's zero high word; frame-one geometry is now
  at offset 18. Pixel offsets also move. All three resource arenas retain their
  original source bytes, and switching back restores the classic memory view.

This is a format counterexample test, not complete map gameplay or a pixel
rendering test. Existing full wireframe validation remains documented in
[EUD_UNIVERSE109.md](EUD_UNIVERSE109.md).

`tests/run_eud_options_ui111.py` exercises the actual popup methods, setting
callbacks, local text refresh, saved preference behavior, host/guest locks,
ordinary-map language access and all five UI translations. Its report records
current source hashes and the exact caller-supplied assets. New checks require
the explanatory text to fit its existing boxes. The host Canvas adapter does
not establish physical Android behavior.

Current receipts are `validation/options-defaults111.json` and
`validation/eud-options111.json`. Historical reports are preserved unchanged.
