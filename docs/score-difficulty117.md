# Score-screen CPU difficulty — test117

Skirmish computer rows show the selected difficulty after their race, for example
`Terran (Normal)`. Easy, Normal, Hard and Original use the existing translations
in all nine supported interface languages. Human and map-authored campaign/UMS
rows retain their existing subtitles.

The native score bridge appends an optional integer at zero-based column 20:
`0=Easy`, `1=Normal`, `2=Hard`, `3=Original`, `-1=not applicable/unknown`.
The previous 19 numeric columns and optional faction name at column 19 remain in
place. Java accepts older 19/20-column rows and rejects unknown/malformed values
without guessing a difficulty.

`campaign_ui::score_cpu_difficulty117` uses the existing initial replay roster
(`rep.players`) to identify computers. A defeated computer remains a computer,
and a departed human remains a human, even when the live controller changes.
The level comes from the running match's `melee_ai_level`, already carried by
save/replay state, rather than the current menu selection. Campaign/UMS context
wins over the melee flag. Plain/imported replay contexts with no known StarDroid
CPU policy return unknown. This change adds no serialized simulation state.

The Java renderer translates race and difficulty separately, then draws the
complete subtitle inside the existing race bounds. Its existing full-string
scaling prevents the suffix from entering the score columns or being ellipsized.

## Verification

- `tests/score_difficulty_checks117.h`, included by the test117 retained UMS
  harness: actual 21-column score output for all four levels, three CPU races,
  solo/network setup; initial roster after defeat/departure; real native
  save/restore/replay; spectator view; invalid owners/levels; actual UMS fixture
  and campaign-context suppression; score queries leave world/hash unchanged.
- `tests/run_score_difficulty117.py`: actual production parser/font/layout on
  original imported artwork and BIN geometry; all nine interface languages,
  all race/level combinations at 1×/2×/3× physical scale; complete-string pixel
  comparisons and score-column isolation; old/malformed metadata; exact native
  stats fixtures from the separate native suite. Optional genuine test116
  exports exercise the former 20-column bridge too. The final Java receipt
  binds the passing native producer report and all four exact stats hashes.

Evidence is written to `validation/ums-regression117.json` and
`validation/score-difficulty117.json` when those runners finish. A development
`--ui-only` run cannot create a passing release report. The host renderer uses
an AWT Canvas adapter and host CJK fallback; it does not represent a physical
Android check or original localized game installation. The plain replay policy
fallback and campaign flag guards are targeted metadata checks, not new full
campaign or external-replay playthrough coverage.
