# StarDroid 1.8.31

Fixes the reproducible Norad II campaign crash reported in [issue #9](https://github.com/kinopiowarrior/StarDroid/issues/9).

When Norad II was destroyed, the mission's defeat cleanup transferred remaining
units to neutral ownership. Moving a Goliath also moved its turret, invalidating
the cleanup loop's next iterator. The loop could then read another list's end
marker as a unit and fail with `array::at`. The unsafe loop was inherited from
the pinned upstream engine and reproduces in both 1.8.1 and 1.8.30.

Cleanup now snapshots generation-checked unit IDs and only transfers units still
belonging to the departing player. It preserves the mission's victory and defeat
rules. It does not suppress bounds errors or modify campaign AI, graphics, or
transport capacity.

Install over the existing app. No data re-import is needed. Save schema remains
28. The replay reader retains its previously supported engine versions, including
171. New recordings use engine174; use 1.8.31 on every multiplayer device to avoid
mixing different cleanup behavior.

ARM32 and older Android support are outside this update. Existing Poker Defense
support and its documented unfinished hidden-training allocation limitation remain.

See `VALIDATION.md` for executed checks. No physical Android test or complete
unassisted campaign playthrough is claimed.
