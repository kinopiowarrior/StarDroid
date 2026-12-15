# StarDroid 1.8.14

- Campaign order warning windows now use red borders and red buttons.
- Starting or resuming a campaign mission dismisses that campaign's order
  warning for that profile, even if the mission is not completed.
- Profile backups preserve this new state. Starting does not count as a win
  or unlock later missions. Clicking OK or entering a briefing is not enough.
- Building previews show red squares only where the footprint is obstructed.
  The squares update as units move, even while the cursor stays still.
- Parent-building and addon previews identify their obstructions separately.

Conditions that affect the whole building, such as missing psionic power or an
invalid refinery location, still mark the whole footprint. Actual placement
rules are unchanged.

Older builds did not record unfinished campaign starts. Existing completed
missions establish that the campaign was played; successfully loading an older
unfinished save records its campaign as started. Unrecorded sessions cannot be
recovered from missing history.

Install over the current release. Existing game-data imports, profiles, saves
and multiplayer protocol compatibility are retained. See VALIDATION.md for
the tests and their limits.
